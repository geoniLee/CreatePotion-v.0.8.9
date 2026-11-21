#pragma once

#include "CoreMinimal.h"
#include "Components/CPInteractableComponent.h"
#include "Resource/CPResourceType.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPHarvestComponent.generated.h"

class UCPResourceDefinition;
class UCPHarvestProfile;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CREATEPOTION_API UCPHarvestComponent : public UCPInteractableComponent
{
	GENERATED_BODY()
	
public:
	UCPHarvestComponent();
	
	void Initialize(const FCPResourceNodeKey& InNodeKey, UCPResourceDefinition* InDefinition,
		int32 InHarvestMultiplier, UCPHarvestProfile* InRuntimeProfile = nullptr,
		bool bInVineProtected = false);
	
	virtual void BeginFocus(AActor* Interactor) override;
	virtual bool CanInteract(AActor* Interactor) const override;
	virtual void BeginTimeInteraction(AActor* Interactor) override;
	virtual bool TryInteract(AActor* Interactor) override;
	virtual UCPInteractionSession* CreateInteractionSession(UObject* SessionOwner, AActor* Interactor) override;
	virtual bool UseInteractionSession() const override;
	
	const UCPHarvestProfile* GetHarvestProfile() const;
	uint32 GetResourceRevision() const { return ResourceRevision; }
	void StopHarvestPresentation(AActor* Interactor);
	UAnimMontage* GetHarvestMontage() const { return HarvestMontage.Get(); }
	
	// 적절한 도구인지 검사
	bool CanReceiveToolHit(ECPHarvestTool Tool, int32 ToolLevel, float BaseDamage) const;
	
	// 도구 피해 적용
	bool ApplyToolHit(AActor* Interactor, ECPHarvestTool Tool, int32 ToolLevel, float BaseDamage,
		const FVector& ImpactFrom);
	
	UFUNCTION(BlueprintPure, Category="Harvest|Tool")
	bool IsToolResource() const;
	
	UFUNCTION(BlueprintPure, Category="Harvest|Tool")
	float GetResourceHealth() const { return CurrentResourceHealth; }
	
	UFUNCTION(BlueprintPure, Category="Harvest|Tool")
	float GetResourceMaxHealth() const;
	
private:
	bool CanHarvest() const;
	bool CommitHarvest(AActor* Interactor);
	void UpdateToolPrompt();
	float CalculateToolDamage(ECPHarvestTool Tool, int32 ToolLevel, float BaseDamage) const;
	float CurrentResourceHealth = 0.f;
	void PlayHarvestPresentation(AActor* Interactor);
	
	// From에서 가장 가까운 채집물 충돌면 위치(충돌 바디가 없으면 액터 위치)
	FVector FindToolImpactPoint(const FVector& From, const FVector& Outside) const;

	// 도구 타격·파괴 이펙트와 소리를 타격 지점에서 재생
	void PlayToolPresentation(const UCPResourceDefinition* Definition, const FVector& ImpactPoint,
		const FVector& FaceToward, bool bBroken) const;
	
	UPROPERTY(Transient) TObjectPtr<UCPResourceDefinition> ResourceDefinition;
	FCPResourceNodeKey NodeKey;
	
	UPROPERTY(Transient)
	TObjectPtr<UCPHarvestProfile> RuntimeHarvestProfile;
	
	int32 HarvestMultiplier = 1;
	uint32 ResourceRevision = 0;
	bool bHarvestCommitted = false;
	bool bCommitInProgress = false;
	bool bVineProtected = false;
	
	UPROPERTY(EditDefaultsOnly, Category="Resource|Animation")
	TObjectPtr<UAnimMontage> HarvestMontage;
	
	UPROPERTY(EditDefaultsOnly, Category="Resource|Sound")
	TObjectPtr<USoundBase> HarvestSound;
};