#include "Field/Actor/CPFieldBarrierActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Resource/System/CPResourceStateSubsystem.h"

ACPFieldBarrierActor::ACPFieldBarrierActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	BarrierMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrierMesh"));
	BarrierMesh->SetupAttachment(Root);
}

void ACPFieldBarrierActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (State != ECPFieldBarrierState::Opening)
	{
		SetActorTickEnabled(false);

		return;
	}

	OpenElapsed += DeltaSeconds;

	const float Alpha = OpenDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp(OpenElapsed / OpenDuration, 0.f, 1.f)
		: 1.f;

	SetDissolve(Alpha);

	if (Alpha >= 1.f)
	{
		FinishOpening();
	}
}

bool ACPFieldBarrierActor::ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor)
{
	if (!HasAuthority() || State != ECPFieldBarrierState::Closed)
	{
		return false;
	}

	if (!OpenTags.HasTagExact(EventTag))
	{
		return false;
	}

	State = ECPFieldBarrierState::Opening;
	OpenElapsed = 0.f;

	PlayStartSound();
	StartLoopSound();
	OnBarrierOpeningStarted(OpenDuration);

	SetActorTickEnabled(true);

	return true;
}

void ACPFieldBarrierActor::BeginPlay()
{
	Super::BeginPlay();

	CreateDissolveMaterials();

	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UCPTimeSubsystem* TimeSubsystem = GI->GetSubsystem<UCPTimeSubsystem>();
	if (TimeSubsystem)
	{
		TimeSubsystem->OnTimeChanged.AddDynamic(this, &ACPFieldBarrierActor::HandleTimeChanged);
	}

	// 저장하는 장애물은 이전에 연 경우 다시 막힐 시각 전까지 열린 채로 시작한다.
	if (!bSaveOpenState) return;

	const FCPResourceNodeKey Key = MakeStateKey();
	const UCPResourceStateSubsystem* StateSubsystem = GI->GetSubsystem<UCPResourceStateSubsystem>();
	const FCPResourceNodeState* SavedState = StateSubsystem && Key.IsValid() ? StateSubsystem->FindState(Key) : nullptr;
	if (SavedState && !StateSubsystem->IsReady(Key))
	{
		CloseAtMinutes = SavedState->RespawnAt;
		SetOpenImmediately();
	}
}

void ACPFieldBarrierActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameInstance* GI = GetGameInstance();
	UCPTimeSubsystem* TimeSubsystem = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
	if (TimeSubsystem)
	{
		TimeSubsystem->OnTimeChanged.RemoveDynamic(this, &ACPFieldBarrierActor::HandleTimeChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void ACPFieldBarrierActor::PostActorCreated()
{
	Super::PostActorCreated();

	if (!BarrierId.IsValid())
	{
		BarrierId = FGuid::NewGuid();
	}
}

void ACPFieldBarrierActor::PostEditImport()
{
	Super::PostEditImport();

	BarrierId = FGuid::NewGuid();
}

void ACPFieldBarrierActor::HandleTimeChanged(int64 Time)
{
	if (State != ECPFieldBarrierState::Open) return;

	UGameInstance* GI = GetGameInstance();
	const UCPTimeSubsystem* TimeSubsystem = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
	if (!TimeSubsystem || TimeSubsystem->GetTotalWorldMinutes() < CloseAtMinutes) return;

	// 캐릭터가 자리에 서 있으면 벽 안에 끼므로 다음 시간 갱신 때 다시 확인한다.
	if (IsPawnInsideBarrier()) return;

	SetClosedImmediately();
	OnBarrierClosed();
}

void ACPFieldBarrierActor::FinishOpening()
{
	StopLoopSound();
	SetOpenImmediately();

	UGameInstance* GI = GetGameInstance();
	const UCPTimeSubsystem* TimeSubsystem = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;

	// 다시 막히지 않는 장애물은 도달하지 않는 시각을 둔다.
	CloseAtMinutes = (bRespawns && TimeSubsystem)
		? TimeSubsystem->GetTotalWorldMinutes() + RespawnMinutes
		: MAX_int64;

	UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	const FCPResourceNodeKey Key = MakeStateKey();
	if (bSaveOpenState && StateSubsystem && Key.IsValid())
	{
		StateSubsystem->GetOrCreateState(Key).RespawnAt = CloseAtMinutes;
	}

	OnBarrierOpened();
}

void ACPFieldBarrierActor::SetClosedImmediately()
{
	State = ECPFieldBarrierState::Closed;
	OpenElapsed = 0.f;

	SetActorTickEnabled(false);
	SetDissolve(0.f);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

void ACPFieldBarrierActor::SetOpenImmediately()
{
	State = ECPFieldBarrierState::Open;

	SetActorTickEnabled(false);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
}

bool ACPFieldBarrierActor::IsPawnInsideBarrier() const
{
	const UWorld* World = GetWorld();
	if (!World) return false;

	TArray<UStaticMeshComponent*> Meshes;
	GetComponents(Meshes);

	// 충돌이 꺼진 상태에서도 쓸 수 있게 메시 경계로 자리를 구한다.
	FBox BarrierBounds(ForceInit);

	for (const UStaticMeshComponent* Mesh : Meshes)
	{
		if (!Mesh) continue;

		BarrierBounds += Mesh->Bounds.GetBox();
	}

	if (!BarrierBounds.IsValid) return false;

	return World->OverlapAnyTestByObjectType(
		BarrierBounds.GetCenter(),
		FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(BarrierBounds.GetExtent()));
}

void ACPFieldBarrierActor::CreateDissolveMaterials()
{
	DissolveMaterials.Reset();

	TArray<UStaticMeshComponent*> Meshes;
	GetComponents(Meshes);

	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (!Mesh) continue;

		for (int32 MaterialIndex = 0; MaterialIndex < Mesh->GetNumMaterials(); ++MaterialIndex)
		{
			UMaterialInstanceDynamic* DynamicMaterial = Mesh->CreateDynamicMaterialInstance(MaterialIndex);
			if (DynamicMaterial)
			{
				DissolveMaterials.Add(DynamicMaterial);
			}
		}
	}
}

void ACPFieldBarrierActor::SetDissolve(float Value)
{
	for (UMaterialInstanceDynamic* DynamicMaterial : DissolveMaterials)
	{
		if (!DynamicMaterial) continue;

		DynamicMaterial->SetScalarParameterValue(DissolveParameterName, Value);
	}
}

FCPResourceNodeKey ACPFieldBarrierActor::MakeStateKey() const
{
	FCPResourceNodeKey Key;

	Key.LevelId = FName(UGameplayStatics::GetCurrentLevelName(this, true));
	Key.SpawnerId = BarrierId;
	Key.SlotIndex = 0;

	return Key;
}
