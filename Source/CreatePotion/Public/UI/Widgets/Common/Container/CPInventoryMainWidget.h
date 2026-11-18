// CPInventoryMainWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "CPInventoryMainWidget.generated.h"

class UCPShopPurchasePopupWidget;

UCLASS()
class CREATEPOTION_API UCPInventoryMainWidget : public UCPContainerMainWidget
{
	GENERATED_BODY()
	
public:
	UCPShopPurchasePopupWidget* GetOrCreateShopPopup();
	
	virtual bool HandleLeftClickOnly(UCPGridSlotWidgetBase* ClickedSlot) override;
	virtual bool HandleCtrlLeftClick(UCPGridSlotWidgetBase* ClickedSlot) override;
	virtual bool HandleShiftLeftClick(UCPGridSlotWidgetBase* ClickedSlot) override;
	virtual bool HandleAltLeftClick(UCPGridSlotWidgetBase* ClickedSlot) override;
	
protected:
	virtual void HandleCloseRequested() override;
	
	UPROPERTY(EditAnywhere, Category = "Shop|UI")
	TSubclassOf<UCPShopPurchasePopupWidget> ShopPopupWidgetClass;
};
