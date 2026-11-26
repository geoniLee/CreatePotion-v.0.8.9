// CPShopRowWidget.h

#pragma once

#include "CoreMinimal.h"
#include "NPC/Components/CPShopContainerComponent.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "Types/CPContainerTypes.h"
#include "CPShopRowWidget.generated.h"

class UImage;
class UTextBlock;
class UCPShopMainWidget;

UCLASS()
class CREATEPOTION_API UCPShopRowWidget : public UCPGridSlotWidgetBase
{
	GENERATED_BODY()
	
public:
	void UpdateRow(const FCPShopProduct& Product);

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	
public:
	// 현재 이 Row가 속한 상점 위젯 - 구매 위젯 팝업에 사용
	UPROPERTY()
	UCPShopMainWidget* OwnerShopWidget = nullptr;

protected:
	UPROPERTY(meta = (BindWidget))
	UImage* ItemIcon;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* BuyPriceText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* StockText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* SellPriceText;
	
private:
	ECPHarvestTool Tool = ECPHarvestTool::None;
};
