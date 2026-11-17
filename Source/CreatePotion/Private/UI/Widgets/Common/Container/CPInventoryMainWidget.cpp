// CPInventoryMainWidget.cpp

#include "UI/Widgets/Common/Container/CPInventoryMainWidget.h"

#include "Components/CPInventoryComponent.h"
#include "UI/Widgets/Common/Container/Shop/CPShopPurchasePopupWidget.h"

UCPShopPurchasePopupWidget* UCPInventoryMainWidget::GetOrCreateShopPopup()
{
	if (!CachedUIManager) return nullptr;

	UCPShopPurchasePopupWidget* Popup = Cast<UCPShopPurchasePopupWidget>(CachedUIManager->FindOpenWidget(ShopPopupWidgetClass));

	if (!Popup){
		Popup = Cast<UCPShopPurchasePopupWidget>(CachedUIManager->PushWidget(ShopPopupWidgetClass));
	}

	return Popup;
}

void UCPInventoryMainWidget::HandleCloseRequested()
{
	if (UCPInventoryComponent* Inventory = PlayerInventory.Get()){
		Inventory->CloseInventoryUI();
	}
}
