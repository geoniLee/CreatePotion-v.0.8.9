// CPPlayerController.h

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "Types/CPContainerTypes.h"
#include "CPPlayerController.generated.h"

class UCPHandItemContainerComponent;
class UInputAction;
class UInputMappingContext;

class UCPItemContainerComponent;
class UCPInventoryComponent;
class UCPDropContainerComponent;

class UCPContainerMainWidget;
class UCPHandHeldItemWidget;
class UCPItemWheelWidget;
class UCPItemDetailPopupWidget;
class UCPDropZoneWidget;
class UCPThrowKeyGuideWidget;

//디버깅용 포션생성 함수용
class UCPForageableItemData;

class FCPInteractionInputProcessor;
class UCPHarvestComponent;

UCLASS()
class CREATEPOTION_API ACPPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Input|PlayerActions")
	void BlockPlayerActions();
	
	UFUNCTION(BlueprintCallable, Category="Input|PlayerActions")
	void UnblockPlayerActions();
	
protected:
	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category = "Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	// 폰 빙의가 변경될 때 엔진이 자동으로 호출해주는 함수
	// TODO[Container] : 추후 멀티플레이 확장시 Dedicated Server 환경에서 Client들은 실행이 되지 않음
	virtual void SetPawn(APawn* InPawn) override;
	
public:
	UPROPERTY(BlueprintReadOnly, Category="Input|PlayerActions")
	bool bActionBlocked = false;

#pragma region DropItem
public:
	UPROPERTY(EditAnywhere, Category = "Container|UI")
	TSubclassOf<UCPDropZoneWidget> DropZoneWidgetClass;

	UPROPERTY()
	UCPDropContainerComponent* DropContainer;

private:
	UPROPERTY()
	UCPDropZoneWidget* DropZoneWidgetInstance;

#pragma endregion

#pragma region PotionThrow
public:
	void ConsumeHeldPotionCharge();
#pragma endregion

#pragma region CarryProp
private:
	void HandlePropAttached(ACPThrowablePropBase* Prop);

	void UpdatePotionHighlight();
	
private:
	// Q/E 장착으로 AttachProp을 호출하는 동안에만 true, 필드로부터 줍기와 구분용
	bool bIsEquippingFromInventory = false;
	
#pragma endregion

#pragma region Wheel
private:
	void OnItemWheelScroll(const FInputActionValue& Value);
	void EquipItemAtGridIndex(int32 GridIndex);

	void HandleFocusedPotionChanged(int32 GridIndex);

public:
	UPROPERTY(EditAnywhere, Category = "Input|Wheel")
	UInputAction* IA_ScrollItem; // Axis1D 휠 값

	UPROPERTY(EditAnywhere, Category = "Input|Wheel")
	UInputAction* IA_EquipFocusedItem; // 휠 클릭

protected:
	UPROPERTY(EditAnywhere, Category = "Input|Wheel")
	UInputMappingContext* IMC_PotionWheel;

private:
	UPROPERTY()
	FCPItemInstance CurrentlyHeldPotionInstance;

	int32 CurrentlyHeldPotionOriginIndex = -1;

	bool bCurrentHeldItemIsFromInventory = false;
#pragma endregion

#pragma region Container
public:
	// 들고 있는 아이템의 수납 또는 장착 취소 처리
	bool OnCarryHeldProp();
	
	void UpdateSlotPlace(int32 DestinationGridIndex, const FCPItemInstance& PlacedInstance);

private:
	bool FindHeldItemSource(UCPItemContainerComponent*& OutContainer, int32& OutGridIndex) const;

protected:
	UPROPERTY(EditAnywhere, Category = "Input|Carry")
	UInputAction* IA_CarryHeldProp;

public:
	// 마우스 클릭으로 "현재 들고 있는 아이템"을 보관할 Container
	UPROPERTY(BlueprintReadWrite, Category = "Container|Drag")
	UCPHandItemContainerComponent* LeftClickPickedContainer = nullptr;

	// 캐싱할 Inventory Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Container|UI")
	UCPInventoryComponent* CachedInventoryComponent = nullptr;
	
	UPROPERTY(EditAnywhere, Category = "Container|UI")
	TSubclassOf<UCPHandHeldItemWidget> HandHeldItemWidgetClass;

	UPROPERTY(EditAnywhere, Category = "Container|UI")
	TSubclassOf<UCPItemWheelWidget> ItemWheelWidgetClass;

private:
	UPROPERTY()
	UCPItemWheelWidget* ItemWheelWidgetInstance;

	UPROPERTY()
	UCPHandHeldItemWidget* HandHeldItemWidgetInstance;

#pragma endregion

#pragma region DetailWidget
public:
	UCPItemDetailPopupWidget* GetOrCreateItemDetailPopup();

	UCPItemDetailPopupWidget* JustGetItemDetailPopup() const { return ItemDetailPopupInstance; }

public:
	UPROPERTY(EditAnywhere, Category = "Container|UI")
	TSubclassOf<UCPItemDetailPopupWidget> ItemDetailPopupWidgetClass;

private:
	UPROPERTY()
	UCPItemDetailPopupWidget* ItemDetailPopupInstance;
#pragma endregion
	
#pragma region KeyGuideWidget
	
public: 
	// 게임 시작 시 키 가이드 초기화
	void InitKeyGuideWidget();
public:
	UPROPERTY(EditAnywhere, Category = "KeyGuide|UI")
	TSubclassOf<UUserWidget> ThrowKeyGuideWidgetClass;
	
	UPROPERTY(EditAnywhere, Category = "KeyGuide|UI")
	TObjectPtr<UCPThrowKeyGuideWidget> ThrowKeyGuideWidget;
	
	UFUNCTION(BlueprintCallable, Category = "KeyGuide|UI")
	void HandleHeldPropChanged(ACPThrowablePropBase* HeldProp);
#pragma endregion
	
#pragma region InputProcessor
public:
	TSharedPtr<FCPInteractionInputProcessor> GetInteractionInputProcessor() const
	{
		return InteractionInputProcessor;
	}
	
private:
	TSharedPtr<FCPInteractionInputProcessor> InteractionInputProcessor;
	
#pragma endregion
	
//디버깅용 포션생성
#pragma region DebugPotionHotkeys
public:
	UFUNCTION(Exec, Category = "Debug|Potion Hotkeys")
	void TestPotion(FName Effect);

	// BP에서 지정한 효과의 포션을 손에 생성한다.
	UFUNCTION(BlueprintCallable, Category = "Debug|Potion Hotkeys")
	void SpawnDebugPotion(UPARAM(meta = (Categories = "Potion.Effect")) const TArray<FGameplayTag>& EffectTags);

private:
	// TEMP: Cauldron과 레벨 이동을 우회하는 포션 생성 기능.
	UPROPERTY(EditDefaultsOnly, Category = "Debug|Potion Hotkeys")
	TObjectPtr<UCPForageableItemData> DebugPotionData;

#pragma endregion
};
