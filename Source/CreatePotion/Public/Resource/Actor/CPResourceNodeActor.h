#pragma once

#include "CoreMinimal.h"
#include "GameCore/Interface/CPPoolable.h"
#include "GameFramework/Actor.h"
#include "Resource/CPResourceType.h"
#include "CPResourceNodeActor.generated.h"

class UNiagaraComponent;
class UCPHarvestProfile;
class UCPHarvestComponent;
class UCPResourceDefinition;

struct FCPResourceIdleFXSnapshot
{
	TWeakObjectPtr<USceneComponent> Component;
	bool bWasVisible = false;
	bool bWasActive = false;
};

UCLASS()
class CREATEPOTION_API ACPResourceNodeActor : public AActor, public ICPPoolable
{
	GENERATED_BODY()
	
public:	
	ACPResourceNodeActor();
	
	void InitializeResource(const FCPResourceNodeKey& InNodeKey, UCPResourceDefinition* InDefinition,
		int32 InHarvestMultiplier, UCPHarvestProfile* InRuntimeProfile = nullptr,
		bool bInVineProtected = false);
	
	// 오브젝트 풀링 관련
	virtual void OnAcquireFromPool_Implementation() override;
	virtual void OnReleaseToPool_Implementation() override;
	
protected:
	virtual void BeginPlay() override;
	
private:
	// 채집물에 해당하는 정보 적용
	void ApplyDefinition();
	
	void CacheNormalIdleFX();
	void ResetIdleFX();
	void ApplyIdlePresentation(bool bSpecial);

private:
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<UStaticMeshComponent> Mesh;
	
	UPROPERTY(VisibleAnywhere, Category =  "Component")
	TObjectPtr<UCPHarvestComponent> HarvestComponent;
	
	UPROPERTY(VisibleAnywhere, Category="Component")
	TObjectPtr<UNiagaraComponent> SpecialIdleFXComponent;
	
	UPROPERTY(EditDefaultsOnly, Category="Resource|FX")
	FName NormalIdleFXTag = TEXT("ResourceIdleFX");
	
	UPROPERTY(VisibleInstanceOnly, Category="Resource")
	FCPResourceNodeKey NodeKey;
	
	UPROPERTY(Transient)
	TObjectPtr<UCPResourceDefinition> ResourceDefinition;
	
	int32 HarvestMultiplier = 1;
	bool bCachedNormalIdleFX = false;
	TArray<FCPResourceIdleFXSnapshot> NormalIdleFX;
};
