#include "Resource/Actor/CPInstancedFieldResource.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Data/CPResourceDefinition.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Resource/Actor/CPResourceNodeActor.h"
#include "Resource/System/CPObjectPoolSubsystem.h"
#include "Resource/System/CPResourceStateSubsystem.h"

namespace
{
	// FNV-1a 32bit 상수값
	constexpr uint32 FieldFNV32OffsetBasis = 2166136261u;
	constexpr uint32 FieldFNV32Prime = 16777619u;
	
	// 스포너의 겹침 검사가 쓰는 스폰 차단 채널(CPResourceSpawner.cpp의 SPAWN_BLOCK_CHANNEL과 같은 값)
	constexpr ECollisionChannel FieldSpawnBlockChannel = ECC_GameTraceChannel2;
}

ACPInstancedFieldResource::ACPInstancedFieldResource()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

void ACPInstancedFieldResource::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCPResourceStateSubsystem* StateSubsystem = GI->GetSubsystem<UCPResourceStateSubsystem>())
		{
			StateSubsystem->OnResourceNodeHarvested.AddUObject(this, &ACPInstancedFieldResource::HandleNodeHarvested);
		}

		if (UCPTimeSubsystem* TimeSubsystem = GI->GetSubsystem<UCPTimeSubsystem>())
		{
			TimeSubsystem->OnTimeChanged.AddDynamic(this, &ACPInstancedFieldResource::HandleTimeChanged);
		}
	}

	BuildSlots();
	
	for (AActor* NestSource : NestSourceActors)
	{
		UPCGComponent* NestPCG = IsValid(NestSource) ? NestSource->FindComponentByClass<UPCGComponent>() : nullptr;
		if (NestPCG)
		{
			NestPCG->OnPCGGraphGeneratedDelegate.AddUObject(this, &ACPInstancedFieldResource::HandleNestsGenerated);
		}
	}

	if (Slots.Num() > 0)
	{
		GetWorldTimerManager().SetTimer(UpdateTimerHandle, this,
			&ACPInstancedFieldResource::UpdateProxies, UpdateInterval, true);
	}
}

void ACPInstancedFieldResource::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(UpdateTimerHandle);
	
	for (AActor* NestSource : NestSourceActors)
	{
		UPCGComponent* NestPCG = IsValid(NestSource) ? NestSource->FindComponentByClass<UPCGComponent>() : nullptr;
		if (NestPCG)
		{
			NestPCG->OnPCGGraphGeneratedDelegate.RemoveAll(this);
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UCPResourceStateSubsystem* StateSubsystem = GI->GetSubsystem<UCPResourceStateSubsystem>())
		{
			StateSubsystem->OnResourceNodeHarvested.RemoveAll(this);
		}

		if (UCPTimeSubsystem* TimeSubsystem = GI->GetSubsystem<UCPTimeSubsystem>())
		{
			TimeSubsystem->OnTimeChanged.RemoveDynamic(this, &ACPInstancedFieldResource::HandleTimeChanged);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ACPInstancedFieldResource::PostActorCreated()
{
	Super::PostActorCreated();

	if (!FieldId.IsValid())
	{
		FieldId = FGuid::NewGuid();
	}
}

void ACPInstancedFieldResource::PostEditImport()
{
	Super::PostEditImport();

	FieldId = FGuid::NewGuid();
}

void ACPInstancedFieldResource::HandleNodeHarvested(const FCPResourceNodeKey& Key)
{
	if (Key.LevelId != GetLevelId() || Key.SpawnerId != FieldId) return;

	const int32* ArrayIndex = SlotArrayIndexByKeyIndex.Find(Key.SlotIndex);
	if (!ArrayIndex) return;

	FCPInstancedResourceSlot& Slot = Slots[*ArrayIndex];

	// 액터 반납은 CommitHarvest가 이어서 수행하므로 여기서는 참조만 비운다.
	Slot.ActiveActor.Reset();
	Slot.bDepleted = true;
	SetInstanceHidden(Slot, true);
	SetSpawnBlocker(Slot, true);
	RemoveNestsOnSlot(Slot);
	DepletedSlots.Add(*ArrayIndex);
}

void ACPInstancedFieldResource::HandleTimeChanged(int64 Time)
{
	UGameInstance* GI = GetGameInstance();
	UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	if (!StateSubsystem) return;

	for (TSet<int32>::TIterator It = DepletedSlots.CreateIterator(); It; ++It)
	{
		FCPInstancedResourceSlot& Slot = Slots[*It];

		if (!StateSubsystem->IsReady(Slot.Key) || IsRespawnBlocked(Slot)) continue;

		Slot.bDepleted = false;
		SetSpawnBlocker(Slot, false);
		SetInstanceHidden(Slot, false);
		It.RemoveCurrent();
	}
}

void ACPInstancedFieldResource::BuildSlots()
{
	UGameInstance* GI = GetGameInstance();
	UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	if (!StateSubsystem || !FieldId.IsValid()) return;

	const FName LevelId = GetLevelId();

	for (AActor* SourceActor : SourceActors)
	{
		if (!IsValid(SourceActor)) continue;

		TInlineComponentArray<UInstancedStaticMeshComponent*> Components;
		SourceActor->GetComponents(Components);

		for (UInstancedStaticMeshComponent* Component : Components)
		{
			UStaticMesh* MeshAsset = Component ? Component->GetStaticMesh() : nullptr;
			if (!MeshAsset) continue;

			const TObjectPtr<UCPResourceDefinition>* Definition = DefinitionByMesh.Find(MeshAsset);
			if (!Definition || !IsValid(*Definition)) continue;

			const int32 InstanceCount = Component->GetInstanceCount();

			for (int32 InstanceIndex = 0; InstanceIndex < InstanceCount; ++InstanceIndex)
			{
				FTransform WorldTransform;
				if (!Component->GetInstanceTransform(InstanceIndex, WorldTransform, true)) continue;

				// 같은 격자에 떨어진 인스턴스는 다음 빈 번호를 쓴다.
				int32 KeyIndex = MakeSlotIndex(WorldTransform.GetLocation());
				while (SlotArrayIndexByKeyIndex.Contains(KeyIndex))
				{
					KeyIndex = (KeyIndex + 1) & 0x7FFFFFFF;
				}

				FCPInstancedResourceSlot Slot;
				Slot.Component = Component;
				Slot.InstanceIndex = InstanceIndex;
				Slot.WorldTransform = WorldTransform;
				Slot.Definition = Definition->Get();
				Slot.Key.LevelId = LevelId;
				Slot.Key.SpawnerId = FieldId;
				Slot.Key.SlotIndex = KeyIndex;

				const int32 ArrayIndex = Slots.Add(Slot);
				SlotArrayIndexByKeyIndex.Add(KeyIndex, ArrayIndex);

				if (!StateSubsystem->IsReady(Slot.Key))
				{
					Slots[ArrayIndex].bDepleted = true;
					SetInstanceHidden(Slots[ArrayIndex], true);
					SetSpawnBlocker(Slots[ArrayIndex], true);
					DepletedSlots.Add(ArrayIndex);
				}
			}
		}
	}
}

void ACPInstancedFieldResource::UpdateProxies()
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn) return;

	const FVector PlayerLocation = Pawn->GetActorLocation();
	const float ActivationSq = FMath::Square(ActivationRadius);
	const float DeactivationSq = FMath::Square(FMath::Max(DeactivationRadius, ActivationRadius));

	for (FCPInstancedResourceSlot& Slot : Slots)
	{
		if (Slot.bDepleted) continue;

		const float DistSq = FVector::DistSquared(PlayerLocation, Slot.WorldTransform.GetLocation());
		const bool bActive = Slot.ActiveActor.IsValid();

		if (!bActive && DistSq <= ActivationSq)
		{
			ActivateSlot(Slot);
		}
		else if (bActive && DistSq > DeactivationSq)
		{
			DeactivateSlot(Slot);
		}
	}
}

void ACPInstancedFieldResource::ActivateSlot(FCPInstancedResourceSlot& Slot)
{
	UCPObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UCPObjectPoolSubsystem>();
	UCPResourceDefinition* Definition = Slot.Definition.Get();
	if (!Pool || !Definition || !ResourceNodeActorClass) return;

	SetInstanceHidden(Slot, true);

	AActor* Acquired = Pool->AcquireActor(ResourceNodeActorClass, Slot.WorldTransform);
	ACPResourceNodeActor* Resource = Cast<ACPResourceNodeActor>(Acquired);

	if (!Resource)
	{
		if (Acquired) Pool->ReleaseActor(Acquired);
		SetInstanceHidden(Slot, false);
		return;
	}

	Resource->InitializeResource(Slot.Key, Definition, 1);
	Slot.ActiveActor = Resource;
}

void ACPInstancedFieldResource::DeactivateSlot(FCPInstancedResourceSlot& Slot)
{
	if (UCPObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UCPObjectPoolSubsystem>())
	{
		Pool->ReleaseActor(Slot.ActiveActor.Get());
	}

	Slot.ActiveActor.Reset();
	SetInstanceHidden(Slot, false);
}

void ACPInstancedFieldResource::SetInstanceHidden(const FCPInstancedResourceSlot& Slot, bool bIsHidden) const
{
	UInstancedStaticMeshComponent* Component = Slot.Component.Get();
	if (!Component || !Component->IsValidInstance(Slot.InstanceIndex)) return;

	FTransform Transform = Slot.WorldTransform;
	if (bIsHidden)
	{
		Transform.SetScale3D(FVector::ZeroVector);
	}

	Component->UpdateInstanceTransform(Slot.InstanceIndex, Transform, true, false, true);
}

void ACPInstancedFieldResource::SetSpawnBlocker(FCPInstancedResourceSlot& Slot, bool bEnabled)
{
	if (!bEnabled)
	{
		if (UStaticMeshComponent* Blocker = Slot.SpawnBlocker.Get())
		{
			Blocker->DestroyComponent();
		}

		Slot.SpawnBlocker.Reset();
		return;
	}

	if (Slot.SpawnBlocker.IsValid()) return;

	const UInstancedStaticMeshComponent* Source = Slot.Component.Get();
	UStaticMesh* MeshAsset = Source ? Source->GetStaticMesh() : nullptr;
	if (!MeshAsset) return;

	UStaticMeshComponent* Blocker = NewObject<UStaticMeshComponent>(this);
	Blocker->SetMobility(EComponentMobility::Movable);
	Blocker->SetStaticMesh(MeshAsset);
	Blocker->SetVisibility(false);
	Blocker->SetCastShadow(false);
	Blocker->SetCanEverAffectNavigation(false);
	Blocker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Blocker->SetCollisionObjectType(ECC_WorldStatic);
	Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(FieldSpawnBlockChannel, ECR_Block);
	Blocker->SetupAttachment(SceneRoot);
	Blocker->RegisterComponent();
	Blocker->SetWorldTransform(Slot.WorldTransform);

	Slot.SpawnBlocker = Blocker;
}

bool ACPInstancedFieldResource::IsRespawnBlocked(const FCPInstancedResourceSlot& Slot) const
{
	const UInstancedStaticMeshComponent* Component = Slot.Component.Get();
	const UStaticMesh* MeshAsset = Component ? Component->GetStaticMesh() : nullptr;
	if (!MeshAsset) return false;

	const FBoxSphereBounds Bounds = MeshAsset->GetBounds().TransformBy(Slot.WorldTransform);

	return GetWorld()->OverlapAnyTestByObjectType(
		Bounds.Origin,
		FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Bounds.SphereRadius + RespawnClearance));
}

int32 ACPInstancedFieldResource::MakeSlotIndex(const FVector& Location) const
{
	uint32 Hash = FieldFNV32OffsetBasis;

	auto Mix = [&Hash](const int32 Value)
	{
		Hash ^= static_cast<uint32>(Value);
		Hash *= FieldFNV32Prime;
	};

	Mix(FMath::RoundToInt32(Location.X / KeyGridSize));
	Mix(FMath::RoundToInt32(Location.Y / KeyGridSize));

	return static_cast<int32>(Hash & 0x7FFFFFFF);
}

FName ACPInstancedFieldResource::GetLevelId() const
{
	return FName(UGameplayStatics::GetCurrentLevelName(this, true));
}