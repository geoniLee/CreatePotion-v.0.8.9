#pragma once

#include "CoreMinimal.h"
#include "Components/CPInteractableComponent.h"
#include "CPFastTravelPillarComponent.generated.h"

// 빠른 이동 기둥의 상호작용을 받아 소유한 기둥 액터에 넘긴다.
UCLASS(ClassGroup = (Custom))
class CREATEPOTION_API UCPFastTravelPillarComponent : public UCPInteractableComponent
{
	GENERATED_BODY()

public:
	UCPFastTravelPillarComponent();

	virtual bool CanInteract(AActor* Interactor) const override;
	virtual bool TryInteract(AActor* Interactor) override;

	// 기둥이 여는 지역 이름을 상호작용 대상 이름으로 띄운다.
	void SetAreaName(const FText& AreaName);
};
