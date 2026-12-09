#include "Resource/Actor/CPResourceSpawner.h"
#include "NiagaraSystem.h"
#include "Components/BoxComponent.h"
#include "Resource/Actor/CPResourceNodeActor.h"
#include "Resource/System/CPResourceStateSubsystem.h"
#include "Data/CPResourceDefinition.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Resource/System/CPObjectPoolSubsystem.h"
#include "Field/Actor/CPRockVineActor.h"
#include "Field/Actor/CPResourceProtectorActor.h"
#include "Kismet/GameplayStatics.h"
#include "Resource/Harvest/CPHarvestProfile.h"

#define GROUND_CHANNEL ECC_GameTraceChannel1
#define SPAWN_BLOCK_CHANNEL ECC_GameTraceChannel2

namespace
{
	// FNV-1a 32bit 상수값
	constexpr uint32 FNV32OffsetBasis = 2166136261u;
	constexpr uint32 FNV32Prime = 16777619u;
}

ACPResourceSpawner::ACPResourceSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
	
	SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnArea"));
	SpawnArea->SetupAttachment(SceneRoot);
	SpawnArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACPResourceSpawner::BeginPlay()
{
	Super::BeginPlay();
	
	UGameInstance* GI = GetGameInstance();
	if (GI)
	{
		UCPResourceStateSubsystem* StateSubsystem = GI->GetSubsystem<UCPResourceStateSubsystem>();
		if (StateSubsystem)
		{
			StateSubsystem->OnResourceNodeHarvested.AddUObject(this, &ACPResourceSpawner::HandleNodeHarvested);
			
			SessionSeed = StateSubsystem->GetSessionSeed();
		}
		
		UCPTimeSubsystem* TimeSubsystem = GI->GetSubsystem<UCPTimeSubsystem>();
		if (TimeSubsystem)
		{
			TimeSubsystem->OnTimeChanged.AddDynamic(this, &ACPResourceSpawner::HandleTimeChanged);
		}
	}

	if (SpawnEntries.Num() == 0)
	{
		//UE_LOG(LogTemp, Warning, TEXT("%s : Resource definition is null"), *GetName());
		
		return;
	}
	
	SpawnAllSlots(); 
}

void ACPResourceSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameInstance* GI = GetGameInstance();
	if (GI)
	{
		UCPResourceStateSubsystem* StateSubsystem = GI->GetSubsystem<UCPResourceStateSubsystem>();
		if (StateSubsystem)
		{
			StateSubsystem->OnResourceNodeHarvested.RemoveAll(this);
		}
		
		UCPTimeSubsystem* TimeSubsystem = GI->GetSubsystem<UCPTimeSubsystem>();
		if (TimeSubsystem)
		{
			TimeSubsystem->OnTimeChanged.RemoveDynamic(this, &ACPResourceSpawner::HandleTimeChanged);
		}
	}
	
	Super::EndPlay(EndPlayReason);
}

void ACPResourceSpawner::PostActorCreated()
{
	Super::PostActorCreated();
	
	if (!SpawnerId.IsValid())
	{
		SpawnerId = FGuid::NewGuid();
	}
}

void ACPResourceSpawner::PostEditImport()
{
	Super::PostEditImport();
	
	SpawnerId = FGuid::NewGuid();
}

void ACPResourceSpawner::HandleNodeHarvested(const FCPResourceNodeKey& Key)
{
	if (Key.LevelId != GetLevelId() || Key.SpawnerId != SpawnerId) return;
	
	PendingRespawnSlots.Add(Key.SlotIndex);
}

void ACPResourceSpawner::HandleTimeChanged(int64 Time)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	
	UCPResourceStateSubsystem* StateSubsystem = GI->GetSubsystem<UCPResourceStateSubsystem>();
	if (!StateSubsystem) return;
	
	TArray<int32> ReadySlots;
	
	for (const int32& SlotIndex : PendingRespawnSlots)
	{
		const FCPResourceNodeKey Key = MakeNodeKey(SlotIndex);
		if (StateSubsystem->IsReady(Key))
		{
			ReadySlots.Add(SlotIndex);
		}
	}
	
	for (const int32& SlotIndex : ReadySlots)
	{
		PendingRespawnSlots.Remove(SlotIndex);
		SpawnSlot(SlotIndex);
	}
}

void ACPResourceSpawner::SpawnAllSlots()
{
	for (int32 SlotIndex = 0; SlotIndex < SpawnCount; ++SlotIndex)
	{
		SpawnSlot(SlotIndex);
	}
}

void ACPResourceSpawner::SpawnSlot(int32 SlotIndex)
{
    UGameInstance* GI = GetGameInstance();
    UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
    if (!StateSubsystem) return;
	
    const FCPResourceNodeKey Key = MakeNodeKey(SlotIndex);
    if (!Key.IsValid()) return;
	
    FCPResourceNodeState& State = StateSubsystem->GetOrCreateState(Key);
    const int32 Generation = State.Generation;
    const bool bVineCleared = State.bVineCleared;

    // 한 번만 얻는 채집물을 이미 채집한 슬롯은 다시 만들지 않는다.
    if (State.bPermanentlyDone) return;

    if (!StateSubsystem->IsReady(Key))
    {
        PendingRespawnSlots.Add(SlotIndex);
    	
        return;
    }
	
    const FCPResourceSpawnEntry* Entry = SelectResource(SlotIndex, Generation);
    UCPResourceDefinition* Definition = Entry ? Entry->ResourceDefinition.Get() : nullptr;
    if (!Definition) return;
	
    const bool bToolResource = Definition->HarvestRoute == ECPResourceHarvestRoute::Tool;
	if (bToolResource && (Definition->RequiredTool == ECPHarvestTool::None
		|| Definition->RequiredToolLevel < 1
		|| !FMath::IsFinite(Definition->ResourceMaxHealth) || Definition->ResourceMaxHealth <= 0.f))
	{
		UE_LOG(LogTemp, Error, TEXT("Invalid tool resource settings: %s"), *GetNameSafe(Definition));
		return;
	}
    if (!bToolResource && (!FMath::IsFinite(Entry->SpecialResourceChance)
        || Entry->SpecialResourceChance < 0.f || Entry->SpecialResourceChance > 1.f))
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid SpecialResourceChance for %s"), *GetNameSafe(Definition));
    	
        return;
    }

    const bool bSpecial = !bToolResource && ShouldSpawnSpecial(SlotIndex, Generation, Entry->SpecialResourceChance);
    const bool bProtected = ShouldSpawnVine(SlotIndex, Generation, Entry->VineProtectionChance);
    UCPHarvestProfile* SelectedProfile = nullptr;
	
    if (bSpecial)
    {
        if (!IsValid(Definition->SpecialIdleFX) || Definition->SpecialHarvestProfiles.IsEmpty())
        {
            UE_LOG(LogTemp, Error, TEXT("Special resource %s needs SpecialIdleFX and profile candidates."),
                *GetNameSafe(Definition));
        	
            return;
        }
    	
        TSet<uint8> Methods;
    	
        for (const TObjectPtr<UCPHarvestProfile>& Candidate : Definition->SpecialHarvestProfiles)
        {
            FString Error;
        	
            if (!IsValid(Candidate) || !Candidate->IsValidProfile(Error))
            {
                UE_LOG(LogTemp, Error, TEXT("Invalid special profile on %s: %s"),
                    *GetNameSafe(Definition), *Error);
                return;
            }
        	
            const uint8 Method = static_cast<uint8>(Candidate->Method);
        	
            if (Methods.Contains(Method))
            {
                UE_LOG(LogTemp, Error, TEXT("Duplicate special minigame method on %s"), *GetNameSafe(Definition));
                return;
            }
        	
            Methods.Add(Method);
        }
    	
        FRandomStream ProfileRandom(MakeSpawnSeed(SlotIndex, Generation, 5));
        const int32 Index = ProfileRandom.RandRange(0, Definition->SpecialHarvestProfiles.Num() - 1);
        SelectedProfile = Definition->SpecialHarvestProfiles[Index].Get();
    }

    const int64 VineMultiplier = bProtected ? Entry->VineHarvestMultiplier : 1;
    const int64 SpecialMultiplier = bSpecial ? Entry->SpecialHarvestMultiplier : 1;
    const int64 FinalMultiplier = VineMultiplier * SpecialMultiplier;
	
    if (VineMultiplier < 1 || SpecialMultiplier < 1 || FinalMultiplier > MAX_int32)
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid or overflowing harvest multiplier for %s"), *GetNameSafe(Definition));
        return;
    }
	
    const int64 FinalCount = static_cast<int64>(Definition->HarvestData.HarvestAmount) * FinalMultiplier;
	
    if (FinalCount <= 0 || FinalCount > MAX_int32)
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid or overflowing harvest count for %s"), *GetNameSafe(Definition));
        return;
    }
	
    FTransform Transform;
	
    if (!TryCalculateSpawnTransform(SlotIndex, Generation, Transform))
    {
        PendingRespawnSlots.Add(SlotIndex);
        return;
    }
	
    UCPObjectPoolSubsystem* Pool = GetWorld()->GetSubsystem<UCPObjectPoolSubsystem>();
    if (!Pool) return;
	
    AActor* Acquired = Pool->AcquireActor(ResourceNodeActorClass, Transform);
    ACPResourceNodeActor* Resource = Cast<ACPResourceNodeActor>(Acquired);
	
    if (!Resource)
    {
        if (Acquired) Pool->ReleaseActor(Acquired);
        return;
    }
	
    ACPResourceProtectorActor* Protector = nullptr;

    // 항목에 보호 액터가 지정돼 있으면 덩굴 대신 그것을 쓴다.
    if (bProtected && !bVineCleared && Entry->ProtectorClass)
    {
        AActor* AcquiredProtector = Pool->AcquireActor(Entry->ProtectorClass, Transform);
        Protector = Cast<ACPResourceProtectorActor>(AcquiredProtector);

        if (!Protector)
        {
            if (AcquiredProtector) Pool->ReleaseActor(AcquiredProtector);
            Pool->ReleaseActor(Resource);

            return;
        }
    }
    else if (bProtected && !bVineCleared)
    {
        AActor* AcquiredVine = Pool->AcquireActor(VineActorClass, Transform);
        ACPRockVineActor* Vine = Cast<ACPRockVineActor>(AcquiredVine);
    	
        if (!Vine)
        {
            if (AcquiredVine) Pool->ReleaseActor(AcquiredVine);
            Pool->ReleaseActor(Resource);
        	
            return;
        }
    	
        Vine->Initialize(Key);
    }
	
    Resource->InitializeResource(Key, Definition, static_cast<int32>(FinalMultiplier), SelectedProfile, bProtected);

    // 채집물의 메시가 정해진 뒤에 보호 액터가 채집물의 겉모습을 바꾼다.
    if (Protector)
    {
        Protector->InitializeProtector(Key, Resource);
    }
}

const FCPResourceSpawnEntry* ACPResourceSpawner::SelectResource(int32 SlotIndex, int32 Generation) const
{
	float TotalWeight = 0.f;
	
	for (const FCPResourceSpawnEntry& Entry : SpawnEntries)
	{
		if (Entry.ResourceDefinition && Entry.Weight > 0.f)
		{
			TotalWeight += Entry.Weight;
		}
	}
	
	if (TotalWeight <= 0.f) return nullptr;
	
	FRandomStream RandomStream(MakeSpawnSeed(SlotIndex, Generation, 1));
	
	const float Roll = RandomStream.FRandRange(0.f, TotalWeight);
	float AccumulatedWeight = 0.f;
	
	for (const FCPResourceSpawnEntry& Entry : SpawnEntries)
	{
		if (!Entry.ResourceDefinition || Entry.Weight <= 0.f) continue;
		
		AccumulatedWeight += Entry.Weight;
		
		if (Roll <=	AccumulatedWeight)
		{
			return &Entry;
		}
	}
	
	return nullptr;
}

FCPResourceNodeKey ACPResourceSpawner::MakeNodeKey(int32 SlotIndex) const
{
	FCPResourceNodeKey Key;
	
	Key.LevelId = GetLevelId();
	Key.SpawnerId = SpawnerId;
	Key.SlotIndex = SlotIndex;
	
	return Key;
}

bool ACPResourceSpawner::TryCalculateSpawnTransform(int32 SlotIndex, int32 Generation, FTransform& OutTransform) const
{
	if (!SpawnArea) return false;
	
	FRandomStream RandomStream(MakeSpawnSeed(SlotIndex, Generation, 2));
	
	// 오브젝트 겹침 방지 시도 횟수
	constexpr int32 MaxAttempts = 10;
	
	for (int i = 0; i < MaxAttempts; ++i)
	{
		const FVector BoxExtent = SpawnArea->GetUnscaledBoxExtent();
		const FVector LocalLocation(
			RandomStream.FRandRange(-BoxExtent.X, BoxExtent.X),
			RandomStream.FRandRange(-BoxExtent.Y, BoxExtent.Y),
			0.f
		);
	
		const FVector BaseLocation = SpawnArea->GetComponentTransform().TransformPosition(LocalLocation);
		const FVector Start = BaseLocation + FVector(0.f, 0.f, BoxExtent.Z);
		const FVector End = BaseLocation - FVector(0.f, 0.f, BoxExtent.Z);
	
		FHitResult Hit;
	
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);
	
		const bool bHit = GetWorld()->LineTraceSingleByChannel(
			Hit,
			Start,
			End,
			GROUND_CHANNEL,
			QueryParams
		);
	
		if (bHit)
		{
			// 오브젝트 겹침 체크
			const bool bBlocked = GetWorld()->OverlapBlockingTestByChannel(
				Hit.ImpactPoint,
				FQuat::Identity,
				SPAWN_BLOCK_CHANNEL,
				FCollisionShape::MakeSphere(50.f),
				QueryParams
			);
			
			if (bBlocked && i < MaxAttempts - 1) continue;
			
			const FVector GroundNormal = Hit.ImpactNormal.GetSafeNormal();
		
			const float Dot = FMath::Clamp(FVector::DotProduct(FVector::UpVector, GroundNormal), -1.f, 1.f);
		
			const float GroundAngle = FMath::RadiansToDegrees(FMath::Acos(Dot));
		
			const FQuat FullAlignRotation = FQuat::FindBetweenNormals(FVector::UpVector, GroundNormal);
		
			const float AllignAlpha = GroundAngle > KINDA_SMALL_NUMBER ?
			FMath::Min(MaxGroundAlignAngle / GroundAngle, 1.f) : 0.f;
		
			const FQuat LimitedAlignRotation = FQuat::Slerp(FQuat::Identity, FullAlignRotation, AllignAlpha);
		
			const float RandomYaw = RandomStream.FRandRange(0.f, 360.f);
		
			const FQuat RandomYawRotation(FVector::UpVector, FMath::DegreesToRadians(RandomYaw));
		
			const FQuat FinalRotation = LimitedAlignRotation * RandomYawRotation;
		
			OutTransform = FTransform(FinalRotation, Hit.ImpactPoint);
			
			return true;
		}
	}
	
	return false;
}

// 레벨 전환 시 위치 보존을 위한 시드 생성 코드
// 채집물은 스포너의 일정 범위 내에 랜덤으로 스폰되고, 스폰된 채집물은 위치를 레벨 전환시에도 보존됨
int32 ACPResourceSpawner::MakeSpawnSeed(int32 SlotIndex, int32 Generation, int32 Salt) const
{
	uint32 Seed = FNV32OffsetBasis;
	
	auto Mix = [&Seed](const int32 Value)
	{
		Seed ^= Value;
		Seed *= FNV32Prime;
	};
	
	Mix(static_cast<uint32>(SessionSeed));
	
	Mix(SpawnerId.A);
	Mix(SpawnerId.B);
	Mix(SpawnerId.C);
	Mix(SpawnerId.D);
	
	Mix(static_cast<uint32>(SlotIndex));
	Mix(static_cast<uint32>(Generation));
	Mix(static_cast<uint32>(Salt));
	
	return static_cast<int32>(Seed & 0x7FFFFFFF);
}

FName ACPResourceSpawner::GetLevelId() const
{
	return FName(UGameplayStatics::GetCurrentLevelName(this, true));
}

bool ACPResourceSpawner::ShouldSpawnVine(int32 SlotIndex, int32 Generation, float VineProtectionChance) const
{
	if (VineProtectionChance <= 0.f) return false;
	if (VineProtectionChance >= 1.f) return true;
	
	FRandomStream RandomStream(MakeSpawnSeed(SlotIndex, Generation, 3));
	
	return RandomStream.FRand() < VineProtectionChance;
}

bool ACPResourceSpawner::ShouldSpawnSpecial(int32 SlotIndex, int32 Generation, float Chance) const
{
	if (Chance <= 0.f) return false;
	if (Chance >= 1.f) return true;
	
	FRandomStream Random(MakeSpawnSeed(SlotIndex, Generation, 4));
	
	return Random.FRand() < Chance;
}