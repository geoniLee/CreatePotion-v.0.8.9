// CPPotionActor.h

#pragma once

#include "CoreMinimal.h"
#include "Lab/Actor/CPThrowablePropBase.h"
#include "CPPotionActor.generated.h"

class UNiagaraSystem;
struct FCPTagDefinitionRow;
class UCPPotionImpactComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

struct FCPPotionVisualColors
{
	FLinearColor LiquidColor01;
	FLinearColor LiquidColor02;
	FLinearColor SurfaceColor01;
};

UCLASS()
class CREATEPOTION_API ACPPotionActor : public ACPThrowablePropBase
{
	GENERATED_BODY()

public:
	ACPPotionActor();

	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void InitializeFromItemData(UCPForageableItemData* ItemData, const TArray<FGameplayTag>& EffectTags = TArray<FGameplayTag>()) override;
	
	// Spawn Impulse 적용
	void ApplySpawnImpulse(const FVector& SpawnImpulse);

protected:
	virtual void HandleThrowStarted(AActor* Thrower) override;
	virtual void HandleThrownImpact(AActor* OtherActor, const FHitResult& HitResult) override;

	void TriggerPotionExplosion(const FHitResult& HitResult);
	
	// 포션 시각 요소 초기화
	void ApplyPotionVisual();
	
	// 포션 색상 갱신
	void UpdatePotionVisual(float DeltaTime);
	
	// 계산된 포션 색상 적용
	void ApplyLiquidMaterialColors() const;
	
	// BP에서 Effect 관련 나이아가라, 사운드 등 구현
	UFUNCTION(BlueprintImplementableEvent, Category = "Potion|Impact", meta = (DisplayName = "On Potion Exploded"))
	void K2_OnPotionExploded(const FHitResult& HitResult);
	
private:
	void EnableSpawnCollision();

	// 날아가던 포션이 물에 들어가면 수면 위치를 구해 그 자리에서 터뜨린다.
	UFUNCTION()
	void HandleMeshBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Potion|Spawn", meta = (AllowPrivateAccess = "true", Units = "s"))
	float CollisionDisabledDuration;
	
	// 포션 Impact Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Potion|Impact", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCPPotionImpactComponent> PotionImpactComponent;
	
	// 포션 Visual(NS, MI)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|visual", meta = (AllowPrivateAccess = "true"))
	FComponentReference LiquidNiagaraComponentReference;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UMaterialInterface> LiquidMaterial;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|visual", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraSystem> ExplosionSystem;
	
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicLiquidMaterial;

	// 포션 색상 변경 값
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|visual", meta = (AllowPrivateAccess = "true"))
	float ColorTransitionDuration;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|visual", meta = (AllowPrivateAccess = "true"))
	float ColorHoldDuration;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Potion|visual", meta = (AllowPrivateAccess = "true"))
	float TransitionNeutralizeStrength;

	FCPPotionVisualColors CurrentVisualColors;
	
	TArray<FCPPotionVisualColors> VisualColors;

	int32 ColorIndex;
	float RemainingTime;
	bool bTransitioning;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Potion|Impact", meta = (AllowPrivateAccess = "true"))
	bool bExplosionTriggered;
};
