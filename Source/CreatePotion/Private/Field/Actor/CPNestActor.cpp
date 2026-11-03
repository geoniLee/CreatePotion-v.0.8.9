#include "Field/Actor/CPNestActor.h"
#include "Data/CPResourceDefinition.h"
#include "Items/CPDroppedItemBase.h"
#include "Resource/System/CPObjectPoolSubsystem.h"

ACPNestActor::ACPNestActor()
{
	DropPoint = CreateDefaultSubobject<USceneComponent>(TEXT("DropPoint"));
	DropPoint->SetupAttachment(Root);
}

bool ACPNestActor::ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor)
{
	if (!HasAuthority() || IsActorBeingDestroyed() || bDropCommitted)
	{
		return false;
	}

	if (!IsValid(DropItemData) || !IsValid(DropPoint)
		|| !DroppedItemClass
		|| DropItemData->HarvestData.HarvestAmount <= 0
		|| !DropItemData->HarvestData.HarvestedItem
		|| DropItemData->Mesh.IsNull())
	{
		return false;
	}

	UWorld* World = GetWorld();
	UCPObjectPoolSubsystem* Pool = World ? World->GetSubsystem<UCPObjectPoolSubsystem>() : nullptr;
	if (!Pool)
	{
		return false;
	}

	auto* DropMesh = DropItemData->Mesh.LoadSynchronous();
	if (!IsValid(DropMesh))
	{
		return false;
	}

	// AcquireActor의 Spawn/초기화 과정에서 재진입해도 중복 생성하지 않는다.
	bDropCommitted = true;

	const FTransform DropTransform(
		FRotator::ZeroRotator, DropPoint->GetComponentLocation());
	AActor* AcquiredActor = Pool->AcquireActor(DroppedItemClass, DropTransform);
	ACPDroppedItemBase* DroppedItem = Cast<ACPDroppedItemBase>(AcquiredActor);
	if (!IsValid(DroppedItem))
	{
		if (IsValid(AcquiredActor))
		{
			Pool->ReleaseActor(AcquiredActor);
		}
		bDropCommitted = false;
		return false;
	}

	DroppedItem->Initialize(
		DropItemData->HarvestData.HarvestedItem,
		DropItemData->HarvestData.HarvestAmount,
		DropMesh);

	const float RandomYaw = FMath::FRandRange(0.f, 360.f);
	const FVector DropDirection = FRotator(0.f, RandomYaw, 0.f).Vector();
	DroppedItem->StartDropMotion(DropDirection);

	PlayStartSound();
	Destroy();
	return true;
}