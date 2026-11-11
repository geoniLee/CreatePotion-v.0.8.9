#pragma once

#include "Abilities/GameplayAbility.h"
#include "Character/GAS/CPFrozenBody.h"
#include "CPGA_PlayerFreeze.generated.h"

UCLASS()
class CREATEPOTION_API UCPGA_PlayerFreeze : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCPGA_PlayerFreeze();
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Freeze", meta = (ClampMin = "0.1", Units = "s"))
	float Duration = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Freeze")
	TObjectPtr<UStaticMesh> IceMesh;

private:
	void Thaw();
	FCPFrozenBody Body;
	TWeakObjectPtr<class UCPInteractionComponent> LockedInteraction;
	FTimerHandle ThawTimer;
	UFUNCTION()
	void OnPlayerDeath(AActor* DamageCauser);
	TWeakObjectPtr<class UCPHealthComponent> Health;
	TWeakObjectPtr<class APlayerController> LockedController;
};
