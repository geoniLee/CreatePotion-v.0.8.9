// CPItemSlotWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "Types/CPContainerTypes.h"
#include "CPItemSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
class UCPItemContainerComponent;

UCLASS()
class CREATEPOTION_API UCPItemSlotWidget : public UCPGridSlotWidgetBase
{
	GENERATED_BODY()

public:
	// ContainerItem 구조체를 전달받아 업데이트 하는 함수
	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	void UpdateSlot(const FContainerItem& ItemData);

	// 빈 칸 상태로 초기화하는 함수
	UFUNCTION(BlueprintCallable, Category = "Inventory|Slot")
	void ClearSlot();

	void SetSlotHighlighted(bool bInHighlighted);

	// 미확인 아이템 표시: 아이콘을 실루엣 텍스처로 교체하고 액체 이미지를 숨김
	// false면 캐싱된 아이템 데이터로 원래 표시를 복원
	void SetUnknownSilhouette(bool bUnknown, UTexture2D* SilhouetteTexture);

protected:
	bool bIsUnknownSilhouette = false;

	virtual void NativeConstruct() override;

	virtual void NativeDestruct() override;

	// 마우스를 (한 번만) 클릭했을 때 발생하는 엔진 자체 이벤트 처리 함수인 NativeOnMouseButtonDown는
	// 부모 클래스 UCPGridSlotWidgetBase에서 처리하도록 리팩토링

	// 마우스를 더블클릭했을 때 발생하는 엔진 자체 이벤트 처리 함수
	// 더블클릭 자체는 아이템이 존재할 때에만 의미가 있기 때문에 이 클래스에서 처리
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	virtual int32 GetClickedSlotGridIndex(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) const override;

	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

public:
	// 현재 이 슬롯이 소유중인 아이템
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory|Slot")
	FContainerItem CachedItemData;

protected:
	UPROPERTY(meta = (BindWidget))
	UImage* ItemIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* LiquidImage;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* StackText;

	UPROPERTY(meta = (BindWidgetOptional))
	UImage* HighlightBorder;

	// 슬롯 하단 아이템 이름 (WBP에 있을 때만 표시, 인벤토리 WBP_ItemSlot에는 없음)
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ItemNameText;

	// 슬롯 하단 태그 이름 (", "로 연결)
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* ItemTagText;

private:
	// ItemNameText / ItemTagText 갱신 (바인딩되지 않은 WBP에서는 아무것도 하지 않음)
	void UpdateInfoText(const FCPItemInstance& Instance);
};
