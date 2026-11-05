#include "Character/Animation/CPAnimNotify_ToolHarvestHit.h"
#include "Character/CPToolHarvestComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

UCPAnimNotify_ToolHarvestHit::UCPAnimNotify_ToolHarvestHit()
{
	bIsNativeBranchingPoint = true;
}

void UCPAnimNotify_ToolHarvestHit::BranchingPointNotify(FBranchingPointNotifyPayload& Payload)
{
	USkeletalMeshComponent* Mesh = Payload.SkelMeshComponent;
	AActor* Owner = Mesh ? Mesh->GetOwner() : nullptr;
	UCPToolHarvestComponent* Tool = IsValid(Owner)
		? Owner->FindComponentByClass<UCPToolHarvestComponent>() : nullptr;
	
	if (IsValid(Tool)) Tool->ApplySwingHit(Mesh, Payload.MontageInstanceID);
}