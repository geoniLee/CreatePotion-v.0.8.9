#include "Items/Potion/CPExplosionCore.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Components/SceneComponent.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "GameFramework/Pawn.h"
#include "GameplayCueManager.h"
#include "GameplayEffectTypes.h"
#include "TimerManager.h"

ACPExplosionCore::ACPExplosionCore()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	GatherCueTag = FGameplayTag::RequestGameplayTag(TEXT("GameplayCue.Potion.ExplosionPull"));
	ExplodeCueTag = FGameplayTag::RequestGameplayTag(TEXT("GameplayCue.Potion.Explosion"));
}

const ACPExplosionCore* ACPExplosionCore::ResolveFromEvent(const FGameplayEventData* EventData)
{
	const ACPExplosionCore* Core = EventData ? Cast<const ACPExplosionCore>(EventData->OptionalObject2.Get()) : nullptr;

	return Core ? Core : GetDefault<ACPExplosionCore>();
}

void ACPExplosionCore::StartExplosion(const TArray<ACPBaseFieldActor*>& InFieldTargets)
{
	FieldTargets.Reset();

	for (ACPBaseFieldActor* FieldTarget : InFieldTargets)
	{
		if (!IsValid(FieldTarget)) continue;

		FieldTargets.Add(FieldTarget);
	}

	FTimerManager& TimerManager = GetWorldTimerManager();

	// 시간이 0인 타이머는 실행되지 않으므로 대기가 없으면 바로 재생한다.
	if (PullDelay > 0.f)
	{
		TimerManager.SetTimer(GatherTimerHandle, this, &ACPExplosionCore::HandleGather, PullDelay, false);
	}
	else
	{
		HandleGather();
	}

	TimerManager.SetTimer(BlastTimerHandle, this, &ACPExplosionCore::HandleBlast, PullDelay + PullDuration, false);
}

void ACPExplosionCore::HandleGather()
{
	ExecuteCueAtCenter(GatherCueTag);
}

void ACPExplosionCore::HandleBlast()
{
	ExecuteCueAtCenter(ExplodeCueTag);

	const FGameplayTag ExplosionTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Explosion"));

	for (const TWeakObjectPtr<ACPBaseFieldActor>& FieldTarget : FieldTargets)
	{
		ACPBaseFieldActor* Target = FieldTarget.Get();
		if (!Target) continue;

		Target->PotionReaction(ExplosionTag, GetInstigator());
	}

	Destroy();
}

void ACPExplosionCore::ExecuteCueAtCenter(const FGameplayTag& CueTag)
{
	if (!CueTag.IsValid()) return;

	FGameplayCueParameters Parameters;
	Parameters.Location = GetActorLocation() + FVector(0.f, 0.f, CenterZOffset);

	// 큐는 위치만 쓰므로 ASC가 없는 이 액터를 대상으로 실행한다.
	UGameplayCueManager::ExecuteGameplayCue_NonReplicated(this, CueTag, Parameters);
}
