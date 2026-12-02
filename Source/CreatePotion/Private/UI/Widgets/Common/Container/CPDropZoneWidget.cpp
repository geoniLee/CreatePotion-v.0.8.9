// CPDropZoneWidget.cpp

#include "UI/Widgets/Common/Container/CPDropZoneWidget.h"

#include "AbilitySystemComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPDropContainerComponent.h"
#include "Components/CPHandItemContainerComponent.h"
#include "Components/CPInventoryComponent.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"

UCPContainerMainWidget* UCPDropZoneWidget::GetContainerWidget() const
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());

	return PC && PC->CachedInventoryComponent ? PC->CachedInventoryComponent->GetInventoryUIInstance() : nullptr;
}

bool UCPDropZoneWidget::HandleLeftClickOnly()
{
	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (!PC || !PC->LeftClickPickedContainer || !PC->LeftClickPickedContainer->IsHoldingItem()) return false;
	
	const UCPContainerMainWidget* InventoryUI = GetContainerWidget();
	if (InventoryUI && InventoryUI->GetExternalContainerUI()) return true;

	const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->GetPawn());
	if (ASC && ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Slime")))) return true;
	
	const FContainerItem& HeldItem = PC->LeftClickPickedContainer->GetContainerItems()[0];

	// 한 번만 얻는 아이템은 버리지 않고 커서에 든 채로 둔다.
	if (HeldItem.Instance.SourceItemData && HeldItem.Instance.SourceItemData->bOneTimeItem) return true;

	int32 RemainingCount = HeldItem.Stacked;

	if (HeldItem.Instance.IsValid()){
		UCPDropContainerComponent::SpawnDroppedProp(HeldItem.Instance.SourceItemData, 1, PC->GetPawn(), HeldItem.Instance.CurrentEffects);
		--RemainingCount;
	}

	if (RemainingCount <= 0){
		PC->LeftClickPickedContainer->ResetHoldingItem();
	}
	
	else{
		PC->LeftClickPickedContainer->SetContainerItemStack(0, RemainingCount);
	}
	
	if (!HeldItem.Instance.IsValid()) return false;
	if (!PC->LeftClickPickedContainer->RemoveItemFromContainer(HeldItem.GridIndex, 1)) return false;
	
	UCPDropContainerComponent::SpawnDroppedProp(HeldItem.Instance.SourceItemData, 1, PC->GetPawn(), HeldItem.Instance.CurrentEffects);
	
	return true;
}
