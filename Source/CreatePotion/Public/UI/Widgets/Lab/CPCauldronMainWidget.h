// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "CPCauldronMainWidget.generated.h"

class UButton;
class UTextBlock;
class UCPItemSlotWidget;
class UCPCauldronComponent;
class UTexture2D;

// 포션 제작 시도 결과 (C++ AddDynamic / BP Bind Event 모두 사용 가능)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCreatePotionFinished, bool, bSuccess);

/*
 * 가마솥 슬롯 입력, 포션 제작과 재료 반환을 처리한다.
 * 창 표시와 이동은 UCPContainerMainWidget의 기존 구현을 사용한다.
 */
UCLASS()
class CREATEPOTION_API UCPCauldronMainWidget : public UCPContainerMainWidget
{
	GENERATED_BODY()

public:
	// 슬롯 컨테이너 바인딩 + 같은 액터의 가마솥 컴포넌트 캐싱
	virtual void BindContainer(UCPItemContainerComponent* InContainer) override;

	// 슬롯 변경 시 예상 결과도 갱신
	virtual void UpdateUI() override;
	
	virtual bool HandleLeftClickOnly(UCPGridSlotWidgetBase* ClickedSlot) override;
	
	virtual bool HandleItemTransferRequest(UCPGridSlotWidgetBase* SourceSlot) override;

	// 예상 결과 슬롯 갱신 (결과가 없으면 슬롯을 숨긴다)
	UFUNCTION(BlueprintCallable, Category = "Lab|Cauldron")
	void RefreshExpectedResult();

	// 포션 제작 버튼 클릭 이벤트. C++ 기본 구현은 CreatePotionFromSlots 호출.
	// BP에서 오버라이드 가능 (Parent 호출 시 기본 제작 로직 유지)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Lab|Cauldron")
	void OnCreatePotionClicked();

	// 제작 배수 설정 (1 ~ 최대 제작 가능 수로 Clamp 후 UI 갱신)
	UFUNCTION(BlueprintCallable, Category = "Lab|Cauldron")
	void SetCraftCount(int32 NewCount);

	// 포션 제작 시도 후 브로드캐스트
	UPROPERTY(BlueprintAssignable, Category = "Lab|Cauldron")
	FOnCreatePotionFinished OnCreatePotionFinished;

	// 가마솥 UI가 열릴 때 적용할 입력 모드
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Input")
	ECPInputMode InputMode = ECPInputMode::UIOnly;

protected:
	virtual void NativeConstruct() override;
	// 어떤 경로로 닫히든(ESC/닫기 버튼/F키 토글) 슬롯 재료를 인벤토리로 반환
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void OnCreatePotionButtonClicked();

	UFUNCTION()
	void OnDecreaseCountClicked();

	UFUNCTION()
	void OnIncreaseCountClicked();

	// 인벤토리 보유량이 바뀌면 최대 제작 수 / 예상 결과 갱신
	UFUNCTION()
	void HandleInventoryUpdated();

	// CraftCount 재Clamp, 텍스트 갱신, 화살표 버튼 활성/비활성
	void RefreshCraftCount();

	UCPItemContainerComponent* GetPlayerInventory() const;

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* CreatePotionButton;

	// 제작 수량 선택 (◀ ▶)
	UPROPERTY(meta = (BindWidgetOptional))
	UButton* DecreaseCountButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* IncreaseCountButton;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* CraftCountText;

	// 현재 선택된 제작 배수
	UPROPERTY(BlueprintReadOnly, Category = "Lab|Cauldron")
	int32 CraftCount = 1;

	// 예상 결과 표시 슬롯 (WBP에서 WBP_ItemSlot을 이 이름으로 배치)
	UPROPERTY(meta = (BindWidgetOptional))
	UCPItemSlotWidget* ExpectedResultSlot;

	// 처음 만드는 포션일 때 결과 슬롯에 표시할 실루엣 이미지
	UPROPERTY(EditDefaultsOnly, Category = "Cauldron|ExpectedResult")
	TSoftObjectPtr<UTexture2D> UnknownPotionTexture;

	UPROPERTY(BlueprintReadOnly, Category = "Lab|Cauldron")
	UCPCauldronComponent* CauldronComponent;

private:
	// 가마솥 UI가 열면서 인벤토리를 열었는지 (원래 열려 있던 인벤토리는 닫지 않기 위함)
	bool bOpenedInventoryOnConstruct = false;
};
