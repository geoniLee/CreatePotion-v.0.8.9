#include "Field/Component/CPFastTravelPillarComponent.h"

#include "Field/Actor/CPFastTravelPillar.h"

UCPFastTravelPillarComponent::UCPFastTravelPillarComponent()
{
	InteractionPrompt = FText::FromString(TEXT("F : 빠른 이동 활성화"));
	TargetName = FName(TEXT("빠른 이동 기둥"));
}

bool UCPFastTravelPillarComponent::CanInteract(AActor* Interactor) const
{
	const ACPFastTravelPillar* Pillar = Cast<ACPFastTravelPillar>(GetOwner());
	return Pillar && !Pillar->IsActivated();
}

bool UCPFastTravelPillarComponent::TryInteract(AActor* Interactor)
{
	if (!Super::TryInteract(Interactor)) return false;

	ACPFastTravelPillar* Pillar = Cast<ACPFastTravelPillar>(GetOwner());
	return Pillar && Pillar->Activate();
}

void UCPFastTravelPillarComponent::SetAreaName(const FText& AreaName)
{
	if (!AreaName.IsEmpty())
	{
		TargetName = FName(*AreaName.ToString());
	}
}
