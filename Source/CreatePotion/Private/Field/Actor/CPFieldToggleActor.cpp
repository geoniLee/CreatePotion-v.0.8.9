#include "Field/Actor/CPFieldToggleActor.h"
#include "Components/PrimitiveComponent.h"
#include "TimerManager.h"

namespace
{
	// 켜진 동안에만 보이고 막는 컴포넌트에 붙이는 컴포넌트 태그
	const FName FieldActiveOnlyTag(TEXT("FieldActiveOnly"));

	// 꺼진 동안에만 보이고 막는 컴포넌트에 붙이는 컴포넌트 태그
	const FName FieldInactiveOnlyTag(TEXT("FieldInactiveOnly"));

	// 켜지면 스케일이 바뀌는 컴포넌트에 붙이는 컴포넌트 태그
	const FName FieldScaledTag(TEXT("FieldScaled"));
}

ACPFieldToggleActor::ACPFieldToggleActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void ACPFieldToggleActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Duration = bFieldActive ? ActivateDuration : DeactivateDuration;
	const float Step = Duration > KINDA_SMALL_NUMBER ? DeltaSeconds / Duration : 1.f;

	ActiveAlpha = FMath::Clamp(ActiveAlpha + (bFieldActive ? Step : -Step), 0.f, 1.f);

	ApplyScale(ActiveAlpha);

	const bool bFinished = bFieldActive ? ActiveAlpha >= 1.f : ActiveAlpha <= 0.f;
	if (!bFinished) return;

	SetActorTickEnabled(false);

	if (!bFieldActive)
	{
		FinishDeactivation();
	}
}

bool ACPFieldToggleActor::ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (DeactivateTags.HasTagExact(EventTag))
	{
		if (!bFieldActive)
		{
			return false;
		}

		SetFieldActive(false);

		return true;
	}

	if (!ActivateTags.HasTagExact(EventTag))
	{
		return false;
	}

	// 켜져 있는 동안 다시 맞으면 남은 시간만 다시 채운다.
	if (ActiveDuration > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			ActiveTimerHandle, this, &ACPFieldToggleActor::HandleActiveExpired, ActiveDuration, false);
	}

	SetFieldActive(true);

	return true;
}

void ACPFieldToggleActor::BeginPlay()
{
	Super::BeginPlay();

	CacheToggleComponents();

	// 꺼진 모양으로 시작한다.
	for (const FCPFieldToggleComponent& Entry : ActiveOnlyComponents)
	{
		SetComponentEnabled(Entry, false);
	}
}

void ACPFieldToggleActor::HandleFieldActiveChanged(bool bNowActive)
{
	OnFieldActiveChanged(bNowActive);
}

void ACPFieldToggleActor::SetFieldActive(bool bNewActive)
{
	if (bFieldActive == bNewActive) return;

	bFieldActive = bNewActive;

	if (bNewActive)
	{
		// 켜질 때는 바로 교체한다. 꺼질 때의 교체는 전환이 끝난 뒤 FinishDeactivation에서 한다.
		for (const FCPFieldToggleComponent& Entry : ActiveOnlyComponents)
		{
			SetComponentEnabled(Entry, true);
		}

		for (const FCPFieldToggleComponent& Entry : InactiveOnlyComponents)
		{
			SetComponentEnabled(Entry, false);
		}

		PlayStartSound();
		StartLoopSound();
	}
	else
	{
		GetWorldTimerManager().ClearTimer(ActiveTimerHandle);
		StopLoopSound();
	}

	SetActorTickEnabled(true);

	HandleFieldActiveChanged(bNewActive);
	OnFieldActiveChangedNative.Broadcast(this, bNewActive);
}

void ACPFieldToggleActor::HandleActiveExpired()
{
	SetFieldActive(false);
}

void ACPFieldToggleActor::FinishDeactivation()
{
	for (const FCPFieldToggleComponent& Entry : ActiveOnlyComponents)
	{
		SetComponentEnabled(Entry, false);
	}

	for (const FCPFieldToggleComponent& Entry : InactiveOnlyComponents)
	{
		SetComponentEnabled(Entry, true);
	}
}

void ACPFieldToggleActor::CacheToggleComponents()
{
	ActiveOnlyComponents.Reset();
	InactiveOnlyComponents.Reset();
	ScaledComponents.Reset();

	TArray<USceneComponent*> SceneComponents;
	GetComponents(SceneComponents);

	for (USceneComponent* Component : SceneComponents)
	{
		if (!Component) continue;

		FCPFieldToggleComponent Entry;
		Entry.Component = Component;
		Entry.OriginalScale = Component->GetRelativeScale3D();
		Entry.bOriginalVisible = Component->GetVisibleFlag();

		if (const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component))
		{
			Entry.OriginalCollision = Primitive->GetCollisionEnabled();
		}

		if (Component->ComponentHasTag(FieldActiveOnlyTag))
		{
			ActiveOnlyComponents.Add(Entry);
		}

		if (Component->ComponentHasTag(FieldInactiveOnlyTag))
		{
			InactiveOnlyComponents.Add(Entry);
		}

		if (Component->ComponentHasTag(FieldScaledTag))
		{
			ScaledComponents.Add(Entry);
		}
	}
}

void ACPFieldToggleActor::SetComponentEnabled(const FCPFieldToggleComponent& Entry, bool bEnabled) const
{
	USceneComponent* Component = Entry.Component.Get();
	if (!Component) return;

	Component->SetVisibility(bEnabled && Entry.bOriginalVisible, true);

	if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component))
	{
		Primitive->SetCollisionEnabled(bEnabled ? Entry.OriginalCollision : ECollisionEnabled::NoCollision);
	}
}

void ACPFieldToggleActor::ApplyScale(float Alpha) const
{
	// 시작과 끝이 부드럽게 이어지는 보간(덩굴의 거대화 전환과 같은 식)
	const float SmoothAlpha = Alpha * Alpha * (3.f - 2.f * Alpha);
	const FVector Multiplier = FMath::Lerp(FVector::OneVector, ActiveScaleMultiplier, SmoothAlpha);

	for (const FCPFieldToggleComponent& Entry : ScaledComponents)
	{
		USceneComponent* Component = Entry.Component.Get();
		if (!Component) continue;

		Component->SetRelativeScale3D(Entry.OriginalScale * Multiplier);
	}
}
