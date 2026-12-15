#pragma once

#include "CoreMinimal.h"
#include "Components/CPInteractableComponent.h"
#include "CPRuinsOfferingComponent.generated.h"

// 봉헌 그릇의 상호작용을 받아 소유한 그릇 액터에 넘긴다.
UCLASS(ClassGroup = (Custom))
class CREATEPOTION_API UCPRuinsOfferingComponent : public UCPInteractableComponent
{
	GENERATED_BODY()

public:
	UCPRuinsOfferingComponent();

	virtual bool CanInteract(AActor* Interactor) const override;
	virtual bool TryInteract(AActor* Interactor) override;

	// 그릇이 요구하는 재료 이름을 상호작용 대상 이름으로 띄운다.
	void SetRequiredItemName(const FText& ItemName);
};
