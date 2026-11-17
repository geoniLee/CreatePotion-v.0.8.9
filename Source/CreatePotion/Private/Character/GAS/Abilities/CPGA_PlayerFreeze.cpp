#include "Character/GAS/Abilities/CPGA_PlayerFreeze.h"

#include "Character/CPHealthComponent.h"
#include "Character/CPInteractionComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"

UCPGA_PlayerFreeze::UCPGA_PlayerFreeze()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	const FGameplayTag Frozen = FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Frozen"));
	FGameplayTagContainer Tags(Frozen);
	Tags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Ability.Reaction.Potion")));
	SetAssetTags(Tags);
	ActivationOwnedTags.AddTag(Frozen);
	const FGameplayTag Carry = FGameplayTag::RequestGameplayTag(TEXT("Ability.Carry"));
	CancelAbilitiesWithTag.AddTag(Carry);
	BlockAbilitiesWithTag.AddTag(Carry);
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

void UCPGA_PlayerFreeze::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
	APlayerController* Controller = Character ? Cast<APlayerController>(Character->GetController()) : nullptr;
	Health = Character ? Character->FindComponentByClass<UCPHealthComponent>() : nullptr;
	if (!Controller || !IceMesh || Duration <= 0.f || (Health.IsValid() && Health->IsDead()))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}
	LockedController = Controller;
	Controller->SetIgnoreMoveInput(true);
	if (Health.IsValid()) Health->OnDeath.AddUniqueDynamic(this, &UCPGA_PlayerFreeze::OnPlayerDeath);
	Body.Freeze(*Character, IceMesh);
	GetWorld()->GetTimerManager().SetTimer(ThawTimer, this, &UCPGA_PlayerFreeze::Thaw, Duration, false);
	LockedInteraction = Character->FindComponentByClass<UCPInteractionComponent>();
	if (LockedInteraction.IsValid()) LockedInteraction->AddInteractionBlock(this);
}

void UCPGA_PlayerFreeze::OnPlayerDeath(AActor* DamageCauser)
{
	Thaw();
}

void UCPGA_PlayerFreeze::Thaw()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UCPGA_PlayerFreeze::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(ThawTimer);
	if (LockedController.IsValid()) LockedController->SetIgnoreMoveInput(false);
	if (Health.IsValid()) Health->OnDeath.RemoveDynamic(this, &UCPGA_PlayerFreeze::OnPlayerDeath);
	Body.Release(!Health.IsValid() || !Health->IsDead());
	if (LockedInteraction.IsValid()) LockedInteraction->RemoveInteractionBlock(this);
	LockedInteraction.Reset();
	LockedController.Reset();
	Health.Reset();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
