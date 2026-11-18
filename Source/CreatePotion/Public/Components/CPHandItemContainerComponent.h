// CPHandItemContainerComponent.cpp

#pragma once

#include "CoreMinimal.h"
#include "Components/CPItemContainerComponent.h"
#include "CPHandItemContainerComponent.generated.h"

UCLASS(ClassGroup = (CPContainer), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPHandItemContainerComponent : public UCPItemContainerComponent
{
	GENERATED_BODY()

public:
	UCPHandItemContainerComponent();
	
	bool IsHoldingItem() const;
	
	bool BeginHoldingItem(const FContainerItem& InItem, UCPItemContainerComponent* OriginContainer, int32 OriginIndex);
	
	void ResetHoldingItem();
	
	void ReturnHeldItemToOrigin();
	
private:
	UPROPERTY()
	UCPItemContainerComponent* LeftClickPickedItemOriginContainer;
	
	int32 LeftClickPickedOriginSlotIndex;
};
