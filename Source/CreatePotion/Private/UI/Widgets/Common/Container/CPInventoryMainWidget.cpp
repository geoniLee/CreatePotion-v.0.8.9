// CPInventoryMainWidget.cpp

#include "UI/Widgets/Common/Container/CPInventoryMainWidget.h"

#include "AbilitySystemComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPDropContainerComponent.h"
#include "Components/CPHandItemContainerComponent.h"
#include "Components/CPInventoryComponent.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "UI/Widgets/Common/Container/CPItemDetailPopupWidget.h"
#include "UI/Widgets/Common/Container/CPItemSlotWidget.h"
#include "UI/Widgets/Common/Container/Shop/CPShopPurchasePopupWidget.h"
#include "UI/Widgets/Common/Container/CPToolSlotBarWidget.h"

UCPShopPurchasePopupWidget* UCPInventoryMainWidget::GetOrCreateShopPopup()
{
	if (!CachedUIManager) return nullptr;

	UCPShopPurchasePopupWidget* Popup = Cast<UCPShopPurchasePopupWidget>(CachedUIManager->FindOpenWidget(ShopPopupWidgetClass));

	if (!Popup){
		Popup = Cast<UCPShopPurchasePopupWidget>(CachedUIManager->PushWidget(ShopPopupWidgetClass));
	}

	return Popup;
}

void UCPInventoryMainWidget::UpdateUI()
{
	Super::UpdateUI();
	
	if (ToolSlotBar){
		ToolSlotBar->RefreshSlots();
	}
}

bool UCPInventoryMainWidget::HandleLeftClickOnly(UCPGridSlotWidgetBase* ClickedSlot)
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
	if (!PC) return false;
	
	if (!(PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->IsHoldingItem())){
		UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
		if (!ItemSlot || !ItemSlot->CachedItemData.Instance.SourceItemData) return false;
		
		// AntiArrow Pattern, 
		FContainerItem PoppedItem;
		if (ClickedSlot->OwnerContainer->PopItemFromContainer(ClickedSlot->SlotGridIndex, PoppedItem)){
			if (PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->
				BeginHoldingItem(PoppedItem, ClickedSlot->OwnerContainer, ClickedSlot->SlotGridIndex)){
				PC->UpdatePotionHighlight();
				if (UCPItemDetailPopupWidget* Popup = PC->JustGetItemDetailPopup()){
					Popup->HideDetail();
				}
			}
		}
		return true;
	}
	
	const bool bIsPlacedAll = ClickedSlot->OwnerContainer->TryPlaceHoldingItem(PC->LeftClickPickedContainer, ClickedSlot->ClickedGridIndex);
	if (bIsPlacedAll){
		PC->LeftClickPickedContainer->ResetHoldingItem();
	}
	return true;
}

bool UCPInventoryMainWidget::HandleCtrlLeftClick(UCPGridSlotWidgetBase* ClickedSlot)
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
	if (!PC) return false;

	UCPContainerMainWidget* ExternalUI = GetExternalContainerUI();
	UCPItemContainerComponent* ExternalContainer = ExternalUI ? ExternalUI->GetTargetContainer() : nullptr;

	if (!ExternalContainer || ClickedSlot->OwnerContainer != PC->CachedInventoryComponent) return false;

	UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
	if (!ItemSlot || !ItemSlot->CachedItemData.Instance.SourceItemData) return false;

	return ExternalUI->HandleItemTransferRequest(ClickedSlot);
}

bool UCPInventoryMainWidget::HandleShiftLeftClick(UCPGridSlotWidgetBase* ClickedSlot)
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());

	if (!PC || (PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->IsHoldingItem())) return false;

	UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
	if (!ItemSlot || !ItemSlot->CachedItemData.Instance.IsValid() || ItemSlot->CachedItemData.Stacked < 2) return false;

	UCPShopPurchasePopupWidget* Popup = GetOrCreateShopPopup();
	if (Popup){
		Popup->OpenForSplit(ClickedSlot->OwnerContainer,ClickedSlot->SlotGridIndex);
	}

	return true;
}

void UCPInventoryMainWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	OnNativeVisibilityChanged.AddUObject(this, &UCPInventoryMainWidget::HandleVisibilityChanged);
}

void UCPInventoryMainWidget::HandleVisibilityChanged(ESlateVisibility InVisibility)
{
	if (!ToolSlotBar)
	{
		return;
	}

	if (InVisibility == ESlateVisibility::Collapsed || InVisibility == ESlateVisibility::Hidden)
	{
		ToolSlotBar->HideDetail();
	}
	else
	{
		ToolSlotBar->RefreshSlots();
	}
}

bool UCPInventoryMainWidget::HandleAltLeftClick(UCPGridSlotWidgetBase* ClickedSlot)
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
	if (!PC) return false;

	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->GetPawn());
	if (ASC && ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Slime")))) return true;
	if (GetExternalContainerUI()) return false;

	UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
	if (!ItemSlot || !ItemSlot->CachedItemData.Instance.SourceItemData) return false;

	// 한 번만 얻는 아이템은 수량을 빼지 않는다.
	if (ItemSlot->CachedItemData.Instance.SourceItemData->bOneTimeItem) return true;

	UCPForageableItemData* ItemData = ItemSlot->CachedItemData.Instance.SourceItemData;
	TArray<FGameplayTag> EffectTags = ItemSlot->CachedItemData.Instance.CurrentEffects;

	if (!ClickedSlot->OwnerContainer->RemoveItemFromContainer(ClickedSlot->SlotGridIndex, 1)) return false;
	UCPDropContainerComponent::SpawnDroppedProp(ItemData, 1, PC->GetPawn(), EffectTags);

	return true;
}

void UCPInventoryMainWidget::HandleCloseRequested()
{
	if (UCPInventoryComponent* Inventory = PlayerInventory.Get()){
		Inventory->CloseInventoryUI();
	}
}
