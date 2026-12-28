// CPPotionEffectTimerWidget.cpp

#include "UI/Widgets/Common/PotionEffect/CPPotionEffectTimerWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Abilities/GameplayAbility.h"
#include "Components/VerticalBox.h"
#include "Data/CPTagDefinitionTypes.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameInstance/Subsystem/CPLevelTravelSubsystem.h"
#include "Settings/CPDTSettings.h"
#include "TimerManager.h"
#include "UI/Widgets/Common/PotionEffect/CPPotionEffectTimerRowWidget.h"
#include "UObject/UnrealType.h"

UCPPotionEffectTimerWidget::UCPPotionEffectTimerWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PotionReactionAbilityTag = FGameplayTag::RequestGameplayTag(TEXT("Ability.Reaction.Potion"), false);
	// Giant/Slime/Stench/Gust는 DurationSeconds, FartLaunch는 ReactionDuration, Freeze는 Duration
	// Explosion(물리 반응, 착지 시 종료)과 Reset(즉시 종료)은 고정 지속시간이 없어 표시하지 않는다
	DurationPropertyNames = { TEXT("DurationSeconds"), TEXT("ReactionDuration"), TEXT("Duration") };
}

void UCPPotionEffectTimerWidget::NativeDestruct()
{
	UnbindFromASC();
	Super::NativeDestruct();
}

void UCPPotionEffectTimerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// HUD 생성 시점에 Pawn이 아직 없거나, 리스폰으로 Pawn이 바뀌는 경우 대응
	if (GetOwningPlayerPawn() != BoundPawn.Get() || !BoundASC.IsValid())
	{
		TryBindToPlayerASC();
	}

	const UAbilitySystemComponent* ASC = BoundASC.Get();
	const UWorld* World = GetWorld();
	if (!ASC || !World) return;

	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (!Spec.IsActive() || ActiveRows.Contains(Spec.Handle)) continue;

		UGameplayAbility* Ability = Spec.GetPrimaryInstance();
		if (!Ability) continue;

		const TOptional<FTimerHandle> Timer = UCPLevelTravelSubsystem::FindPotionDurationTimer(*Ability);
		if (!Timer.IsSet()) continue;

		const float Remaining = World->GetTimerManager().GetTimerRemaining(Timer.GetValue());
		if (Remaining > 0.f)
		{
			AddEffectRow(*Ability, FindAbilityDuration(Ability), Remaining);
		}
	}
}

void UCPPotionEffectTimerWidget::TryBindToPlayerASC()
{
	APawn* Pawn = GetOwningPlayerPawn();
	UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
	if (Pawn == BoundPawn.Get() && ASC == BoundASC.Get()) return;

	UnbindFromASC();
	BoundPawn = Pawn;
	if (!ASC) return;

	BoundASC = ASC;
	ActivatedHandle = ASC->AbilityActivatedCallbacks.AddUObject(this, &UCPPotionEffectTimerWidget::HandleAbilityActivated);
	EndedHandle = ASC->OnAbilityEnded.AddUObject(this, &UCPPotionEffectTimerWidget::HandleAbilityEnded);
}

void UCPPotionEffectTimerWidget::UnbindFromASC()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->AbilityActivatedCallbacks.Remove(ActivatedHandle);
		ASC->OnAbilityEnded.Remove(EndedHandle);
	}
	ActivatedHandle.Reset();
	EndedHandle.Reset();
	BoundASC.Reset();
	BoundPawn.Reset();

	if (VB_EffectTimers) VB_EffectTimers->ClearChildren();
	ActiveRows.Reset();
}

void UCPPotionEffectTimerWidget::HandleAbilityActivated(UGameplayAbility* Ability)
{
	// 시작 직후 실패로 바로 종료된 GA는 표시하지 않는다.
	if (!Ability || !Ability->IsActive()) return;
	// 이 효과들은 활성화 직후 타이머가 설정된 다음 NativeTick에서 남은 시간을 읽는다.
	if (UCPLevelTravelSubsystem::FindPotionDurationTimer(*Ability).IsSet()) return;

	const float Duration = FindAbilityDuration(Ability);
	AddEffectRow(*Ability, Duration, Duration);
}

void UCPPotionEffectTimerWidget::AddEffectRow(UGameplayAbility& Ability, float Duration, float Remaining)
{
	if (Duration <= 0.f || !VB_EffectTimers || !RowWidgetClass) return;
	if (PotionReactionAbilityTag.IsValid() && !Ability.GetAssetTags().HasTagExact(PotionReactionAbilityTag)) return;

	const FGameplayAbilitySpecHandle SpecHandle = Ability.GetCurrentAbilitySpecHandle();
	if (TObjectPtr<UCPPotionEffectTimerRowWidget> OldRow; ActiveRows.RemoveAndCopyValue(SpecHandle, OldRow) && OldRow)
	{
		OldRow->RemoveFromParent();
	}

	UCPPotionEffectTimerRowWidget* Row = CreateWidget<UCPPotionEffectTimerRowWidget>(this, RowWidgetClass);
	if (!Row) return;

	const FGameplayTag PotionTag = FindPotionEffectTag(&Ability);
	FText DisplayName = PotionTag.IsValid()
		? FText::FromString(PotionTag.GetTagName().ToString().RightChop(FString(TEXT("Potion.Effect.")).Len()))
		: FText::FromString(Ability.GetClass()->GetName());
	FLinearColor Color = FLinearColor::White;

	const UCPDTSettings* DTSettings = GetDefault<UCPDTSettings>();
	const UDataTable* TagDefinitionTable = DTSettings ? DTSettings->TagDefinitionTable.LoadSynchronous() : nullptr;
	if (const FCPTagDefinitionRow* TagDefinition = PotionTag.IsValid() ? FCPTagDefinitionLookup::FindRow(TagDefinitionTable, PotionTag) : nullptr)
	{
		DisplayName = TagDefinition->DisplayName;
		Color = TagDefinition->LiquidColor01;
	}

	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	Row->SetEffectData(DisplayName, Color, Duration, Now - (Duration - Remaining));
	VB_EffectTimers->AddChildToVerticalBox(Row);
	ActiveRows.Add(SpecHandle, Row);
}

void UCPPotionEffectTimerWidget::HandleAbilityEnded(const FAbilityEndedData& EndedData)
{
	TObjectPtr<UCPPotionEffectTimerRowWidget> Row;
	if (ActiveRows.RemoveAndCopyValue(EndedData.AbilitySpecHandle, Row) && Row)
	{
		Row->RemoveFromParent();
	}
}

float UCPPotionEffectTimerWidget::FindAbilityDuration(const UGameplayAbility* Ability) const
{
	// 플레이어 포션 GA들의 protected UPROPERTY를 이름으로 읽는다. BP에서 수정한 값도 반영된다.
	for (const FName& PropertyName : DurationPropertyNames)
	{
		if (const FFloatProperty* DurationProperty = FindFProperty<FFloatProperty>(Ability->GetClass(), PropertyName))
		{
			return DurationProperty->GetPropertyValue_InContainer(Ability);
		}
	}
	return 0.f;
}

FGameplayTag UCPPotionEffectTimerWidget::FindPotionEffectTag(const UGameplayAbility* Ability) const
{
	static const FString PotionEffectPrefix = TEXT("Potion.Effect.");
	static const FString StateEffectPrefix = TEXT("State.Effect.");

	// 1) 트리거 태그 (Potion.Effect.X). AbilityTriggers는 protected UPROPERTY
	if (const FArrayProperty* TriggersProperty = FindFProperty<FArrayProperty>(UGameplayAbility::StaticClass(), TEXT("AbilityTriggers")))
	{
		FScriptArrayHelper Triggers(TriggersProperty, TriggersProperty->ContainerPtrToValuePtr<void>(Ability));
		for (int32 Index = 0; Index < Triggers.Num(); ++Index)
		{
			const FAbilityTriggerData* Trigger = reinterpret_cast<const FAbilityTriggerData*>(Triggers.GetRawPtr(Index));
			if (Trigger && Trigger->TriggerTag.GetTagName().ToString().StartsWith(PotionEffectPrefix))
			{
				return Trigger->TriggerTag;
			}
		}
	}

	// 2) AssetTag State.Effect.X → Potion.Effect.X
	for (const FGameplayTag& AssetTag : Ability->GetAssetTags())
	{
		const FString TagString = AssetTag.GetTagName().ToString();
		if (TagString.StartsWith(StateEffectPrefix))
		{
			const FString PotionTagString = PotionEffectPrefix + TagString.RightChop(StateEffectPrefix.Len());
			return FGameplayTag::RequestGameplayTag(FName(*PotionTagString), false);
		}
	}
	return FGameplayTag();
}
