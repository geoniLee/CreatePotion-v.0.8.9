#include "Field/Component/CPRuinsOfferingComponent.h"

#include "Field/Actor/CPRuinsOfferingBowl.h"

UCPRuinsOfferingComponent::UCPRuinsOfferingComponent()
{
	InteractionPrompt = FText::FromString(TEXT("F : 재료 바치기"));
	TargetName = FName(TEXT("봉헌 그릇"));
}

bool UCPRuinsOfferingComponent::CanInteract(AActor* Interactor) const
{
	const ACPRuinsOfferingBowl* Bowl = Cast<ACPRuinsOfferingBowl>(GetOwner());
	return Bowl && !Bowl->IsFilled();
}

bool UCPRuinsOfferingComponent::TryInteract(AActor* Interactor)
{
	if (!Super::TryInteract(Interactor)) return false;

	ACPRuinsOfferingBowl* Bowl = Cast<ACPRuinsOfferingBowl>(GetOwner());
	return Bowl && Bowl->TryOffer(Interactor);
}

void UCPRuinsOfferingComponent::SetRequiredItemName(const FText& ItemName)
{
	if (!ItemName.IsEmpty())
	{
		TargetName = FName(*ItemName.ToString());
	}
}
