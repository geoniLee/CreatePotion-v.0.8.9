// CPGridSlotWidgetBase.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPGridSlotWidgetBase.generated.h"

class UCPContainerMainWidget;
class UCPItemContainerComponent;

UCLASS()
class CREATEPOTION_API UCPGridSlotWidgetBase : public UCPBaseUserWidget
{
	GENERATED_BODY()

protected:
	// 클릭과 보조키를 감지하고 소속 컨테이너 Widget의 입력 가상함수로 전달한다.
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	
	virtual int32 GetClickedSlotGridIndex(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) const { return SlotGridIndex; }

	virtual UCPContainerMainWidget* GetContainerWidget() const;
	
	virtual bool HandleLeftClickOnly();
	virtual bool HandleCtrlLeftClick();
	virtual bool HandleShiftLeftClick();
	virtual bool HandleAltLeftClick();
	
public:
	// 모든 슬롯(빈 슬롯 포함)이 반드시 가져야 하는 정보
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Container|Data")
	UCPItemContainerComponent* OwnerContainer;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Container|Data")
	int32 SlotGridIndex = -1;

	// 아이템을 놓을 때 클릭한 Index
	UPROPERTY(BlueprintReadOnly, Category = "Container|Data")
	int32 ClickedGridIndex = -1;
};
