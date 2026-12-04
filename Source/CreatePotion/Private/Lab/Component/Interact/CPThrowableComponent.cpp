#include "Lab/Component/Interact/CPThrowableComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Components/CPInventoryComponent.h"
#include "Lab/Actor/CPThrowablePropBase.h"

UCPThrowableComponent::UCPThrowableComponent()
{
	TargetName = FName(TEXT("Prop"));
	InteractionPrompt = FText::FromString(TEXT("들기"));
}

bool UCPThrowableComponent::CanInteract(AActor* Interactor) const
{
	const ACPThrowablePropBase* Prop = Cast<ACPThrowablePropBase>(GetOwner());
	if (!IsValid(Prop) || !Prop->CanBePickedUp()) return false;
	
	const FCPItemInstance InventoryInstance = Prop->GetWorkingIngredient().MakeInventoryInstance();
	if (!InventoryInstance.IsValid()) return false;
	
	UCPInventoryComponent* Inventory = IsValid(Interactor) ? Interactor->FindComponentByClass<UCPInventoryComponent>() : nullptr;
	if (!Inventory) return false;
	
	return Inventory->CanStoreItem(InventoryInstance);
}

bool UCPThrowableComponent::TryInteract(AActor* Interactor)
{
	if (!Super::TryInteract(Interactor)) return false;

	UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Interactor);
	if (!IsValid(AbilitySystem)) return false;

	static const FGameplayTag PickupEventTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Event.Carry.Pickup")));
	FGameplayEventData EventData;
	EventData.EventTag = PickupEventTag;
	EventData.Instigator = Interactor;
	EventData.Target = GetOwner();

	AbilitySystem->HandleGameplayEvent(PickupEventTag, &EventData);
	return true;
}

void UCPThrowableComponent::SetTargetName(FName InTargetName)
{
	TargetName = InTargetName;
	RefreshUI();
}
