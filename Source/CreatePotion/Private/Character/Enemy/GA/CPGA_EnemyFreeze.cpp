#include "Character/Enemy/GA/CPGA_EnemyFreeze.h"

#include "Character/Enemy/CPEnemyCharacter.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"

UCPGA_EnemyFreeze::UCPGA_EnemyFreeze()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	const FGameplayTag Frozen = FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Frozen"));
	FGameplayTagContainer Tags(Frozen);
	Tags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Reaction.Potion")));
	SetAssetTags(Tags);
	ActivationOwnedTags.AddTag(Frozen);
	ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Immunity.Potion.FartLaunch")));
	ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Immunity.Potion.Explosion")));
	ActivationOwnedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Immunity.Potion.Slime")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Immunity.Potion.All")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Immunity.Potion.Freeze")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.Reaction.Potion")));
	FAbilityTriggerData Trigger;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	Trigger.TriggerTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Freeze"));
	AbilityTriggers.Add(Trigger);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shell(TEXT("/Game/CreatePotion/Items/Potion/VFX/Freeze/SM_FrozenShell"));
	IceMesh = Shell.Object;
}

void UCPGA_EnemyFreeze::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACPEnemyCharacter* Enemy = Cast<ACPEnemyCharacter>(GetAvatarActorFromActorInfo());
	if (!Enemy || Enemy->IsDead() || !IceMesh || Duration <= 0.f)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}
	FrozenEnemy = Enemy;
	Enemy->CancelAttack();
	EnemyDeathHandle = Enemy->OnEnemyDying.AddUObject(this, &UCPGA_EnemyFreeze::Thaw);
	Body.PauseAI(*Enemy);
	Body.Freeze(*Enemy, IceMesh);
	GetWorld()->GetTimerManager().SetTimer(ThawTimer, this, &UCPGA_EnemyFreeze::Thaw, Duration, false);
}

void UCPGA_EnemyFreeze::Thaw()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UCPGA_EnemyFreeze::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(ThawTimer);
	if (FrozenEnemy.IsValid()) FrozenEnemy->OnEnemyDying.Remove(EnemyDeathHandle);
	Body.Release(FrozenEnemy.IsValid() && !FrozenEnemy->IsDead());
	FrozenEnemy.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
