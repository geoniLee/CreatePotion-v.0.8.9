// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Types/CPItemInstanceTypes.h"
#include "Components/CPInteractableComponent.h"
#include "GameInstance/Subsystem/CPCauldronSubsystem.h"
#include "CPCauldronComponent.generated.h"

struct FCPTagDefinitionRow;
class ACPAlchemyProp;
class UPrimitiveComponent;
class UCPItemContainerComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCauldronInteracted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCauldronEffectsChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCauldronPotionCreated);

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CREATEPOTION_API UCPCauldronComponent : public UCPInteractableComponent
{
	GENERATED_BODY()

public:
	// Life Cycle
	UCPCauldronComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	// 상호작용
	virtual void BeginFocus(AActor* Interactor) override;
	virtual bool TryInteract(AActor* Interactor) override;
	virtual bool CanInteract(AActor* Interactor) const override;
	
	// Getter
	UFUNCTION(BlueprintPure, Category = "Lab|Interaction")
	TArray<FGameplayTag> GetEffectTags() const;
	
	UFUNCTION(BlueprintPure, Category = "Lab|Interaction")
	TArray<FCPItemInstance> GetIngredientInstance() const;
	
	FCPCauldronSaveData GetSaveData() const;
	void LoadSaveData(const FCPCauldronSaveData& InSaveData);
	
	// 포션 생성 (BP 호출)
	UFUNCTION(BlueprintCallable, Category = "Lab|Interaction")
	bool CreatePotion();

	// 슬롯 컨테이너의 재료(슬롯 순서)로 포션 생성. 성공 시 슬롯을 비운다. (BP 호출)
	UFUNCTION(BlueprintCallable, Category = "Lab|Interaction")
	bool CreatePotionFromSlots(UCPItemContainerComponent* SlotContainer);

	// 슬롯에 남은 재료를 인벤토리로 되돌린다. (UI 닫힐 때 BP 호출)
	UFUNCTION(BlueprintCallable, Category = "Lab|Interaction")
	void ReturnSlotItemsToInventory(UCPItemContainerComponent* SlotContainer, UCPItemContainerComponent* Inventory);

	// 슬롯 재료로 만들어질 포션을 미리 계산 (가마솥 상태는 변경하지 않음). 결과 없으면 false
	UFUNCTION(BlueprintCallable, Category = "Lab|Interaction")
	bool GetExpectedPotionFromSlots(UCPItemContainerComponent* SlotContainer, FCPItemInstance& OutPotion, int32& OutCount);

	// 슬롯 재료 + 인벤토리 보유량으로 만들 수 있는 최대 제작 배수 (1 이상, MaxCraftCount 제한). 슬롯이 비면 0
	UFUNCTION(BlueprintPure, Category = "Lab|Interaction")
	int32 GetMaxCraftCount(const UCPItemContainerComponent* SlotContainer, const UCPItemContainerComponent* Inventory) const;

	// CraftCount배로 제작. 추가 재료 (CraftCount-1)개씩을 Inventory에서 차감 (BP 호출)
	UFUNCTION(BlueprintCallable, Category = "Lab|Interaction")
	bool CreatePotionBatchFromSlots(UCPItemContainerComponent* SlotContainer, UCPItemContainerComponent* Inventory, int32 CraftCount);

private:
	// CreatePotion 본체. CraftMultiplier배만큼 포션 생성
	bool CreatePotionInternal(int32 CraftMultiplier);

	// CreatePotionFromSlots 본체. CraftMultiplier배만큼 포션 생성
	bool CreatePotionFromSlotsInternal(UCPItemContainerComponent* SlotContainer, int32 CraftMultiplier);

	// 슬롯 재료별 1배치 필요 개수 (ItemID → 개수)
	TMap<FName, int32> GetSlotIngredientNeeds(const UCPItemContainerComponent* SlotContainer) const;

	// 현재 가마솥이 해당 재료를 받을 수 있는지 검사
	bool CanAcceptProp(const ACPAlchemyProp* Prop) const;

	// 슬롯 순서(GridIndex)대로 재료 투입 (CreatePotionFromSlots / 미리보기 공용)
	void AddIngredientsFromSlots(const UCPItemContainerComponent* SlotContainer);

	// 재료 1개를 투입하고 태그 조합 처리 (HandleIngredientOverlap과 동일한 태그 로직)
	void AddIngredientInstance(const FCPItemInstance& Ingredient);
	
	// 태그 조합
	void ResolveTagCombinations(int32 NewTagIndex);
	
	// 새로 들어온 태그에 해당하는 DT Row 탐색
	bool FindTagDefinitionRow(const FGameplayTag& Tag, const FCPTagDefinitionRow*& OutRow) const;
	
	// IngredientTrigger의 Bounds 상단 Spawn 위치 계산
	FTransform MakePotionTransform() const;
	
	// 포션 생성 직후 적용할 Impulse 계산
	FVector MakeSpawnImpulse() const;
	
	// 가마솥 내부 Trigger 진입 처리
	UFUNCTION()
	void HandleIngredientOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComponent,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Lab|Interaction")
	FOnCauldronInteracted OnCauldronInteracted;
	
	UPROPERTY(BlueprintAssignable, Category = "Lab|Interaction")
	FOnCauldronEffectsChanged OnEffectsChanged;
	
	UPROPERTY(BlueprintAssignable, Category = "Lab|Interaction")
	FOnCauldronPotionCreated OnCauldronPotionCreated;
private:
	UPROPERTY(VisibleAnywhere, Category = "Lab|Interaction")
	TArray<FCPItemInstance> IngredientInstances;
	
	UPROPERTY(VisibleAnywhere, Category = "Lab|Interaction")
	TArray<FGameplayTag> IngredientTags;
	
	UPROPERTY(VisibleAnywhere, Category = "Lab|Interaction")
	TArray<FGameplayTag> CombinedTags;

	UPROPERTY(EditAnywhere, Category = "Lab|Interaction")
	int32 MaxSlotCount;

	// true: 슬롯 UI 방식 (빈 가마솥도 F키로 UI 열기, 투척 재료는 받지 않음)
	// false: 기존 투척 방식
	UPROPERTY(EditAnywhere, Category = "Lab|Interaction")
	bool bUseSlotUI = true;

	// 가마솥 내부에 배치한 Box/Sphere Collision 지정
	UPROPERTY(EditAnywhere, Category = "Lab|Interaction")
	FComponentReference IngredientTrigger;
	
	// Impulse 값
	UPROPERTY(EditAnywhere, Category = "Lab|Potion")
	float UpImpulse;
	
	UPROPERTY(EditAnywhere, Category = "Lab|Potion")
	float RandomImpulseMin;
	
	UPROPERTY(EditAnywhere, Category = "Lab|Potion")
	float RandomImpulseMax;

	// 포션 생성 이펙트 재생 후 실제 포션이 나오기까지의 지연 시간(초). 0이면 즉시 생성
	UPROPERTY(EditAnywhere, Category = "Lab|Potion", meta = (ClampMin = "0.0"))
	float PotionSpawnDelay = 1.0f;

	// 한 번에 제작할 수 있는 최대 배수
	UPROPERTY(EditAnywhere, Category = "Lab|Potion", meta = (ClampMin = "1"))
	int32 MaxCraftCount = 10;

	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> BoundIngredientTrigger;
};
