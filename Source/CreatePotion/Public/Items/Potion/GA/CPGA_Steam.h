#pragma once

#include "Abilities/GameplayAbility.h"
#include "CPGA_Steam.generated.h"

UCLASS()
class CREATEPOTION_API UCPGA_Steam : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCPGA_Steam();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Steam")
	TSubclassOf<class ACPSteamCloud> CloudClass;
};
