// CPLabContainerComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/CPItemContainerComponent.h"
#include "CPLabContainerComponent.generated.h"

UCLASS()
class CREATEPOTION_API UCPLabContainerComponent : public UCPItemContainerComponent
{
	GENERATED_BODY()
	
public:
	UCPLabContainerComponent();

	TArray<UCPForageableItemData*> GetIngredientsData() const;

	virtual bool CanAcceptInstance(const FCPItemInstance& InInstance, int32 IgnoreGridIndex = INDEX_NONE) const override;

	// true면 같은 재료(SourceItemData)는 한 번만 넣을 수 있음
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container|Settings")
	bool bUniqueIngredients = false;

	// true면 포션(bIsPotion)은 넣을 수 없음
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Container|Settings")
	bool bRejectPotions = true;
	
};
