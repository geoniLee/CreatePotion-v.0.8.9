// CPItemSlotWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "Types/CPContainerTypes.h"
#include "CPItemSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;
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

	// true면 아이콘 브러시 크기를 텍스처 원본 크기에 맞춤 (ScaleBox로 비율 유지할 때 사용)
	UPROPERTY(EditAnywhere, Category = "Inventory|Slot")
	bool bMatchIconTextureSize = false;

	// 아이콘 영역을 슬롯 크기 대비 비율로 표시 (1.0 = 꽉 채움). WBP에 IconScaleBox가 있을 때만 적용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory|Slot", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float IconScale = 1.0f;

	UPROPERTY(meta = (BindWidgetOptional))
	UWidget* IconScaleBox;

	// false면 슬롯 배경(Img_Background)을 숨김 (예: 가마솥 예상 결과 슬롯을 투명하게)
	UPROPERTY(EditAnywhere, Category = "Inventory|Slot")
	bool bShowSlotBackground = true;

	UPROPERTY(meta = (BindWidgetOptional))
	UWidget* Img_Background;

	// 하단 이름/태그 박스를 Y로 추가 이동 (예: 가마솥 예상 결과 슬롯을 CauldronMouth 아래로)
	UPROPERTY(EditAnywhere, Category = "Inventory|Slot")
	float InfoTextOffsetY = 0.0f;

	UPROPERTY(meta = (BindWidgetOptional))
	UWidget* ItemInfoBox;

private:
	// ItemNameText / ItemTagText 갱신 (바인딩되지 않은 WBP에서는 아무것도 하지 않음)
	void UpdateInfoText(const FCPItemInstance& Instance);
};
