// CPHUDBase.cpp

#include "UI/HUD/CPHUDBase.h"
#include "Blueprint/UserWidget.h"
#include "Character/CPToolHarvestComponent.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/Notification/CPCommonNotificationWidget.h"
#include "Data/CPForageableItemData.h"
#include "Data/CPTagDefinitionTypes.h"
#include "GameInstance/Subsystem/CPToolProgressSubsystem.h"
#include "Field/FastTravel/CPFastTravelSubsystem.h"
#include "Quest/QuestManager.h"
#include "UI/Widgets/Lab/CPNewPotionNotifWidget.h"

void ACPHUDBase::BeginPlay()
{
	Super::BeginPlay();
	
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		UE_LOG(LogTemp, Error, TEXT("[CPHUDBase]GameInstance가 유효하지 않습니다."));
		return;
	}
	CachedUIManager = GI->GetSubsystem<UCPUIManagerSubsystem>();
	if (!CachedUIManager)
	{
		UE_LOG(LogTemp, Error, TEXT("[CPHUDBase]CachedUIManager가 유효하지 않습니다."));
		return;
	}
	
	if (MainHUDWidgetClass)
	{
		CachedUIManager->PushWidget(MainHUDWidgetClass);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[%s] MainHUDWidgetClass가 지정되지 않았습니다."), *GetName());
	}

	
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	if (UISettings)
	{
		NotificationWidgetClass = UISettings->NotificationWidgetClass.LoadSynchronous();	
	}
	
	if(!IsValid(NotificationWidgetClass))
	{
		UE_LOG(LogTemp, Warning, TEXT("[CPHUDBase]NotificationWidgetClass가 유효하지 않습니다."));
	}
	
	// 포션 효과 남은 시간 표시는 모든 맵 공통
	if (UISettings)
	{
		if (TSubclassOf<UUserWidget> PotionEffectTimerClass = UISettings->PotionEffectTimerWidgetClass.LoadSynchronous())
		{
			CachedUIManager->PushWidget(PotionEffectTimerClass);
		}

		// 슬라임 피격 연출(화면 모서리 붉은 플래시)도 모든 맵 공통
		if (TSubclassOf<UUserWidget> HitVignetteClass = UISettings->HitVignetteWidgetClass.LoadSynchronous())
		{
			CachedUIManager->PushWidget(HitVignetteClass);
		}
	}
	
	if (UCPToolProgressSubsystem* ToolProgress = GI->GetSubsystem<UCPToolProgressSubsystem>())
	{
		ToolUnlockedHandle = ToolProgress->OnToolUnlocked.AddUObject(this, &ACPHUDBase::HandleToolUnlocked);
	}

	if (UCPFastTravelSubsystem* FastTravel = GI->GetSubsystem<UCPFastTravelSubsystem>())
	{
		FastTravelUnlockedHandle = FastTravel->OnAreaUnlocked.AddUObject(this, &ACPHUDBase::HandleFastTravelAreaUnlocked);
	}

	if (UQuestManager* QuestManager = GI->GetSubsystem<UQuestManager>())
	{
		QuestManager->OnQuestUnlocked.AddDynamic(this, &ACPHUDBase::HandleQuestUnlocked);
	}
	
	OnMainHUDWidgetCreated();
	
	
}

void ACPHUDBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	
	UGameInstance* GI = GetGameInstance();
	if (UCPToolProgressSubsystem* ToolProgress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr)
	{
		ToolProgress->OnToolUnlocked.Remove(ToolUnlockedHandle);
	}
	ToolUnlockedHandle.Reset();

	if (UCPFastTravelSubsystem* FastTravel = GI ? GI->GetSubsystem<UCPFastTravelSubsystem>() : nullptr)
	{
		FastTravel->OnAreaUnlocked.Remove(FastTravelUnlockedHandle);
	}
	FastTravelUnlockedHandle.Reset();

	if (UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr)
	{
		QuestManager->OnQuestUnlocked.RemoveDynamic(this, &ACPHUDBase::HandleQuestUnlocked);
	}
	
	Super::EndPlay(EndPlayReason);
}

void ACPHUDBase::HandleQuestUnlocked(FName QuestID, FName OwningNPCId)
{
	if (!IsValid(NotificationWidgetClass)) return;

	UGameInstance* GI = GetGameInstance();
	UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return;

	UCPCommonNotificationWidget* NotificationWidget = Cast<UCPCommonNotificationWidget>(
		CreateWidget(GetOwningPlayerController(), NotificationWidgetClass));
	if (!IsValid(NotificationWidget)) return;

	FFormatNamedArguments Args;
	Args.Add(TEXT("Title"), QuestManager->GetQuestTitle(QuestID));

	const FText Message = FText::Format(
		NSLOCTEXT("Notice", "QuestUnlocked", "새 의뢰를 받을 수 있어요: {Title}"),
		Args);
	NotificationWidget->SetNotificationText(Message);
	NotificationWidget->ShowNotification();
}

void ACPHUDBase::HandleToolUnlocked(ECPHarvestTool Tool)
{
	if (!IsValid(NotificationWidgetClass)) return;

	// 표시할 이름은 플레이어 폰의 도구 설정에서 읽는다
	FText ToolName;
	const APawn* Pawn = GetOwningPawn();
	const UCPToolHarvestComponent* ToolComponent = Pawn
		? Pawn->FindComponentByClass<UCPToolHarvestComponent>() : nullptr;
	if (ToolComponent)
	{
		for (int32 Index = 0; Index < ToolComponent->Tools.Num(); ++Index)
		{
			if (ToolComponent->Tools[Index].Tool != Tool) continue;

			ToolName = ToolComponent->GetToolSlotInfo(Index).DisplayName;
			break;
		}
	}
	if (ToolName.IsEmpty())
	{
		ToolName = NSLOCTEXT("Notice", "UnlockedToolFallbackName", "새 도구");
	}

	UCPCommonNotificationWidget* NotificationWidget = Cast<UCPCommonNotificationWidget>(
		CreateWidget(GetOwningPlayerController(), NotificationWidgetClass));
	if (!IsValid(NotificationWidget)) return;

	FFormatNamedArguments Args;
	Args.Add(TEXT("Tool"), ToolName);

	const FText Message = FText::Format(
		NSLOCTEXT("Notice", "ToolUnlocked", "{Tool}|hpp(을,를) 사용할 수 있게 되었어요"),
		Args);
	NotificationWidget->SetNotificationText(Message);
	NotificationWidget->ShowNotification();
}

void ACPHUDBase::HandleFastTravelAreaUnlocked(FName AreaId, const FText& DisplayName)
{
	if (!IsValid(NotificationWidgetClass)) return;

	UCPCommonNotificationWidget* NotificationWidget = Cast<UCPCommonNotificationWidget>(
		CreateWidget(GetOwningPlayerController(), NotificationWidgetClass));
	if (!IsValid(NotificationWidget)) return;

	FFormatNamedArguments Args;
	Args.Add(TEXT("Area"), DisplayName.IsEmpty() ? FText::FromName(AreaId) : DisplayName);

	const FText Message = FText::Format(
		NSLOCTEXT("Notice", "FastTravelUnlocked", "{Area}|hpp(으로,로) 빠르게 이동할 수 있게 되었어요"),
		Args);
	NotificationWidget->SetNotificationText(Message);
	NotificationWidget->SetInputPrompt(ECPNotificationPrompt::Map);
	NotificationWidget->ShowNotification();
}

void ACPHUDBase::HandleForageableCodexRegistered(UCPForageableItemData* ItemData)
{
	UE_LOG(LogTemp, Warning, TEXT("[CPHUDBase]ForageableCodexUpdated"));
	
	UCPCommonNotificationWidget* NotificationWidget = Cast<UCPCommonNotificationWidget>(CreateWidget(GetOwningPlayerController(), NotificationWidgetClass));
	if (!IsValid(NotificationWidget)) return;
	
	FFormatNamedArguments Args;
	Args.Add(TEXT("Item"), ItemData->DisplayName);
	
	const FText Message = FText::Format(
		NSLOCTEXT("Notice", "ForageableRegistered", "{Item}|hpp(을,를) 도감에 기록했어요"), 
		Args);
	NotificationWidget->SetNotificationText(Message);
	NotificationWidget->ShowNotification();
}

void ACPHUDBase::HandleNPCCodexRegistered(UCPNPCDataAsset* NPCData)
{
}

void ACPHUDBase::HandleNewPotionPickedUp(const FCPItemInstance& Potion)
{
	if (!CachedUIManager || !NewPotionNotifWidgetClass) return;

	if (UCPNewPotionNotifWidget* Popup = Cast<UCPNewPotionNotifWidget>(CachedUIManager->PushWidget(NewPotionNotifWidgetClass)))
	{
		Popup->SetNewPotion(Potion);
	}
}

void ACPHUDBase::HandlePotionCodexRegistered(const FCPItemInstance& Potion)
{
	UCPCommonNotificationWidget* NotificationWidget = Cast<UCPCommonNotificationWidget>(CreateWidget(GetOwningPlayerController(), NotificationWidgetClass));
	if (!IsValid(NotificationWidget)) return;

	FFormatNamedArguments Args;
	Args.Add(TEXT("Item"), Potion.GetDisplayName());

	const FText Message = FText::Format(
		NSLOCTEXT("Notice", "PotionRegistered", "{Item}|hpp(을,를) 도감에 기록했어요"),
		Args);
	NotificationWidget->SetNotificationText(Message);
	NotificationWidget->ShowNotification();
}

void ACPHUDBase::HandleCodexTagsDiscovered(const TArray<FGameplayTag>& NewTags)
{
	if (NewTags.IsEmpty() || !IsValid(NotificationWidgetClass)) return;

	UCPCommonNotificationWidget* NotificationWidget = Cast<UCPCommonNotificationWidget>(CreateWidget(GetOwningPlayerController(), NotificationWidgetClass));
	if (!IsValid(NotificationWidget)) return;

	// 새 태그 이름을 한 줄로 묶어서 한 번만 알림
	TArray<FText> TagNames;
	TagNames.Reserve(NewTags.Num());
	for (const FGameplayTag& Tag : NewTags)
	{
		TagNames.Add(FCPTagDefinitionLookup::GetDisplayName(Tag));
	}

	FFormatNamedArguments Args;
	Args.Add(TEXT("Item"), FText::Join(FText::FromString(TEXT(", ")), TagNames));

	const FText Message = FText::Format(
		NSLOCTEXT("Notice", "TagsDiscovered", "{Item} 태그를 도감에 기록했어요"),
		Args);
	NotificationWidget->SetNotificationText(Message);
	NotificationWidget->ShowNotification();
}

void ACPHUDBase::OnMainHUDWidgetCreated()
{
	UGameInstance* GI = GetGameInstance();
	UCPCodexSubsystem* CodexSubsystem = GI->GetSubsystem<UCPCodexSubsystem>();
	if (!CodexSubsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[CPHUDBase]CodexSubsystem이 유효하지 않습니다."));
		return;
	}
	
	CodexSubsystem->OnForageableCodexRegistered.AddDynamic(this, &ACPHUDBase::HandleForageableCodexRegistered);
	CodexSubsystem->OnNPCCodexRegistered.AddDynamic(this, &ACPHUDBase::HandleNPCCodexRegistered);
	CodexSubsystem->OnPotionCodexRegistered.AddUniqueDynamic(this, &ACPHUDBase::HandlePotionCodexRegistered);
	CodexSubsystem->OnCodexTagsDiscovered.AddUniqueDynamic(this, &ACPHUDBase::HandleCodexTagsDiscovered);
}
