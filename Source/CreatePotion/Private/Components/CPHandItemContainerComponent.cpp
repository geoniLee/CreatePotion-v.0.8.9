// CPHandItemContainerComponent.cpp

#include "Components/CPHandItemContainerComponent.h"

#include "Character/CPPlayerController.h"
#include "Components/CPInventoryComponent.h"
#include "UI/Context/CPContainerContextBase.h"

UCPHandItemContainerComponent::UCPHandItemContainerComponent()
{
	ContainerType = EContainerType::Slot1D;
	MaxSlots = 1;
	TargetContext = EUITargetContext::Hand;
	LeftClickPickedItemOriginContainer = nullptr;
	LeftClickPickedOriginSlotIndex = -1;
}

bool UCPHandItemContainerComponent::IsHoldingItem() const
{
	return GetContainerItems().Num() > 0;
}

bool UCPHandItemContainerComponent::BeginHoldingItem(const FContainerItem& InItem,
	UCPItemContainerComponent* OriginContainer, int32 OriginIndex)
{
	if (IsHoldingItem() || !InItem.Instance.IsValid()) return false;

	FContainerItem HeldItem = InItem;
	HeldItem.GridIndex = 0;
	
	AddContainerItem(HeldItem);
	
	LeftClickPickedItemOriginContainer = OriginContainer;
	LeftClickPickedOriginSlotIndex = OriginIndex;

	return true;
}

void UCPHandItemContainerComponent::ResetHoldingItem()
{
	ClearContainerItems();
	
	LeftClickPickedItemOriginContainer = nullptr;
	LeftClickPickedOriginSlotIndex = -1;
}

void UCPHandItemContainerComponent::ReturnHeldItemToOrigin()
{
	if (!IsHoldingItem()) return;
	
	UCPInventoryComponent* Inventory = GetOwner()->FindComponentByClass<UCPInventoryComponent>();
	
	APawn* Pawn = Cast<APawn>(GetOwner());
	ACPPlayerController* PC = Pawn ? Cast<ACPPlayerController>(Pawn->GetController()) : nullptr;
	
	FContainerItem Held = GetContainerItems()[0];
	UCPItemContainerComponent* Origin = LeftClickPickedItemOriginContainer;
	int32 Remaining = Held.Stacked;
	
	// 원래 칸에 반환
	if (Origin && Origin->CanPlaceItemAt(Held, LeftClickPickedOriginSlotIndex)){
		Origin->TryPlaceHoldingItem(this, LeftClickPickedOriginSlotIndex);
		
		Remaining = GetContainerItems().Num() > 0 ? GetContainerItems()[0].Stacked : 0;
	}
	
	// 원래 컨테이너의 다른 자리로 반환
	if (Remaining > 0 && Origin){
		Remaining = Origin->TryGetItemFromInstance(Held.Instance, Remaining);
	}
	
	// 가방으로 반환
	if (Remaining > 0 && Inventory && Inventory != Origin){
		Remaining = Inventory->TryGetItemFromInstance(Held.Instance, Remaining);
	}
	
	// 남은 수량은 기존 Context의 드롭 구현 사용
	if (Remaining && PC && PC->CurrentContextHandler){
		PC->CurrentContextHandler->SpawnDroppedProp(
			Held.Instance.SourceItemData, Remaining, Pawn, Held.Instance.CurrentEffects);
	}
	
	ResetHoldingItem();
}
