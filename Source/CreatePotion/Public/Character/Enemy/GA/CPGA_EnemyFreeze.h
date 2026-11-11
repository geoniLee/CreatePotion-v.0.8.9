#pragma once

#include "Abilities/GameplayAbility.h"
#include "Character/GAS/CPFrozenBody.h"
#include "CPGA_EnemyFreeze.generated.h"

UCLASS()
class CREATEPOTION_API UCPGA_EnemyFreeze : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCPGA_EnemyFreeze();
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
	FTimerHandle ThawTimer;
	TWeakObjectPtr<class ACPEnemyCharacter> FrozenEnemy;
	FDelegateHandle EnemyDeathHandle;
};
