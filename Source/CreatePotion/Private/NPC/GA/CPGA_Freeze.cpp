#include "NPC/GA/CPGA_Freeze.h"

#include "NPC/CPBaseNPC.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"

UCPGA_Freeze::UCPGA_Freeze()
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
	ImmunityTag = FGameplayTag::RequestGameplayTag(TEXT("Immunity.Potion.Freeze"));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.Reaction.Potion")));
	ActivationBlockedTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("State.NPC.Displaced")));
	// An ongoing NPC reaction blocks freezing. While frozen, only the listed immunities apply.
	ActivationOwnedTags.RemoveTag(FGameplayTag::RequestGameplayTag(TEXT("State.Reaction.Potion")));
	FAbilityTriggerData Trigger;
	Trigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	Trigger.TriggerTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Freeze"));
	AbilityTriggers.Add(Trigger);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shell(TEXT("/Game/CreatePotion/Items/Potion/VFX/Freeze/SM_FrozenShell"));
	IceMesh = Shell.Object;
}

void UCPGA_Freeze::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACPBaseNPC* NPC = GetValidatedOwningPotionNPC(Handle, ActorInfo, ActivationInfo);
	if (!NPC) return;
	if (!IceMesh || Duration <= 0.f)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}
	Body.PauseAI(*NPC);
	Body.Freeze(*NPC, IceMesh);
	GetWorld()->GetTimerManager().SetTimer(ThawTimer, this, &UCPGA_Freeze::Thaw, Duration, false);
}

void UCPGA_Freeze::Thaw()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UCPGA_Freeze::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(ThawTimer);
	Body.Release(true);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
