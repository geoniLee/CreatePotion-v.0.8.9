// CPShopMainWidget.cpp

#include "UI/Widgets/Common/Container/CPShopMainWidget.h"
#include "Components/VerticalBox.h"

#include "CreatePotion.h"
#include "Components/CPItemContainerComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPInventoryComponent.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "UI/Widgets/Common/Container/CPInventoryMainWidget.h"
#include "UI/Widgets/Common/Container/CPShopRowWidget.h"
#include "UI/Widgets/Common/Container/Shop/CPShopPurchasePopupWidget.h"


void UCPShopMainWidget::BindContainer(UCPItemContainerComponent* InContainer)
{
	if (!InContainer)
	{
		return;
	}

	TargetContainer = InContainer;

	TargetContainer->OnContainerUpdated.AddDynamic(this, &UCPShopMainWidget::UpdateUI);

	UpdateUI();
}

void UCPShopMainWidget::UpdateUI()
{
	if (!TargetContainer || !ShopRowContainer || !ShopRowWidgetClass) return;

	ShopRowContainer->ClearChildren();

	for (const FContainerItem& Item : TargetContainer->GetContainerItems()){
		if (!Item.Instance.SourceItemData) continue;

		UCPShopRowWidget* Row = CreateWidget<UCPShopRowWidget>(this, ShopRowWidgetClass);
		if (Row){
			Row->UpdateRow(Item);
			Row->OwnerContainer = TargetContainer;
			Row->OwnerShopWidget = this;   // 추가
			ShopRowContainer->AddChild(Row);
		}
	}
}

void UCPShopMainWidget::OpenPurchasePopup(UCPItemContainerComponent* ShopContainer, int32 GridIndex)
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (!PC || !PC->CachedInventoryComponent) return;
	
	UCPInventoryMainWidget* InventoryUI = Cast<UCPInventoryMainWidget>(
		PC->CachedInventoryComponent->GetInventoryUIInstance());

	UCPShopPurchasePopupWidget* Popup =
		InventoryUI ? InventoryUI->GetOrCreateShopPopup() : nullptr;

	if (Popup){
		Popup->OpenForPurchase(
			ShopContainer, GridIndex, PC->CachedInventoryComponent);
	}
}

bool UCPShopMainWidget::HandleItemTransferRequest(UCPGridSlotWidgetBase* SourceSlot)
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(SourceSlot->GetOwningPlayer());
	if (!PC || !PC->CachedInventoryComponent || !TargetContainer) return false;

	UCPInventoryMainWidget* InventoryUI = Cast<UCPInventoryMainWidget>(PC->CachedInventoryComponent->GetInventoryUIInstance());
	UCPShopPurchasePopupWidget* Popup = InventoryUI ? InventoryUI->GetOrCreateShopPopup() : nullptr;

	if (Popup){
		Popup->OpenForSale(SourceSlot->OwnerContainer, SourceSlot->SlotGridIndex, TargetContainer, PC->CachedInventoryComponent);
	}

	return true;
}

void UCPShopMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer())){
		PC->BlockPlayerActions();
	}
}

void UCPShopMainWidget::NativeDestruct()
{
	if (UCPInventoryComponent* Inventory = PlayerInventory.Get()){
		Inventory->CloseInventoryUI();
	}
	
	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer())){
		PC->UnblockPlayerActions();
	}
	
	Super::NativeDestruct();
}
