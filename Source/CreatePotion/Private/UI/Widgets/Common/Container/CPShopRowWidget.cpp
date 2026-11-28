// CPShopRowWidget.cpp

#include "UI/Widgets/Common/Container/CPShopRowWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

#include "CreatePotion.h"
#include "Data/CPForageableItemData.h"
#include "UI/Widgets/Common/Container/CPShopMainWidget.h"

void UCPShopRowWidget::UpdateRow(const FCPShopProduct& Product)
{
	SlotGridIndex = Product.GridIndex;
	Tool = Product.Tool;

	if (ItemIcon){
		ItemIcon->SetBrushFromTexture(Product.Icon, true);
	}

	if (BuyPriceText){
		BuyPriceText->SetText(Product.GetCostText(1));
	}

	if (StockText){
		StockText->SetText(FText::AsNumber(Product.Stock));
	}

	if (SellPriceText){
		SellPriceText->SetText(FText::AsNumber(Product.SellPrice));
	}
}

FReply UCPShopRowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && OwnerShopWidget && OwnerContainer){
		OwnerShopWidget->OpenPurchasePopup(OwnerContainer, SlotGridIndex, Tool);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
