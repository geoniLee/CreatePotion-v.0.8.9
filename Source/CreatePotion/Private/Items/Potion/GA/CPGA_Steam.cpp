#include "Items/Potion/GA/CPGA_Steam.h"

#include "Engine/World.h"
#include "Items/Potion/CPSteamCloud.h"

UCPGA_Steam::UCPGA_Steam()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	CloudClass = ACPSteamCloud::StaticClass();
}

void UCPGA_Steam::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const FHitResult* Hit = TriggerEventData ? TriggerEventData->ContextHandle.GetHitResult() : nullptr;
	const bool bSpawned = Hit && CloudClass && GetWorld()->SpawnActor<ACPSteamCloud>(CloudClass, Hit->ImpactPoint, FRotator::ZeroRotator);
	EndAbility(Handle, ActorInfo, ActivationInfo, false, !bSpawned);
}
