#include "Field/Actor/CPFieldDoorActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Field/Actor/CPFieldToggleActor.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"

namespace
{
	// 문 자리에 캐릭터가 있어 닫지 못했을 때 다시 시도하는 간격
	constexpr float DoorwayRetrySeconds = 0.5f;
}

ACPFieldDoorActor::ACPFieldDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Root);
	DoorMesh->SetMobility(EComponentMobility::Movable);

	InsideTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("InsideTrigger"));
	InsideTrigger->SetupAttachment(Root);
	InsideTrigger->SetBoxExtent(FVector(200.f, 400.f, 150.f));
	InsideTrigger->SetRelativeLocation(FVector(-300.f, 0.f, 150.f));

	// 캐릭터와의 겹침만 검사한다. 시야·카메라 추적과 포션은 막지 않는다.
	InsideTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InsideTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	InsideTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	InsideTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InsideTrigger->SetGenerateOverlapEvents(true);
	InsideTrigger->SetCanEverAffectNavigation(false);
}

void ACPFieldDoorActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Step = SwingDuration > KINDA_SMALL_NUMBER ? DeltaSeconds / SwingDuration : 1.f;

	OpenAlpha = FMath::Clamp(OpenAlpha + (bDoorOpen ? Step : -Step), 0.f, 1.f);

	ApplySwing(OpenAlpha);

	const bool bFinished = bDoorOpen ? OpenAlpha >= 1.f : OpenAlpha <= 0.f;
	if (!bFinished) return;

	SetActorTickEnabled(false);

	if (!bDoorOpen)
	{
		FinishClosing();
	}
}

void ACPFieldDoorActor::BeginPlay()
{
	Super::BeginPlay();

	ClosedCollision = DoorMesh->GetCollisionEnabled();
	ClosedRelativeLocation = DoorMesh->GetRelativeLocation();
	ClosedRelativeRotation = DoorMesh->GetRelativeRotation().Quaternion();
	ClosedDoorwayBounds = DoorMesh->Bounds.GetBox();

	// 경첩은 문 메시의 -Y쪽 끝, 바닥 높이에 둔다. 메시가 없으면 제자리에서 돈다.
	HingeLocation = ClosedRelativeLocation;

	if (const UStaticMesh* Mesh = DoorMesh->GetStaticMesh())
	{
		const FBox MeshBox = Mesh->GetBoundingBox();
		const FVector HingeInMesh(MeshBox.GetCenter().X, MeshBox.Min.Y, MeshBox.Min.Z);

		HingeLocation = DoorMesh->GetRelativeTransform().TransformPosition(HingeInMesh);
	}

	for (ACPFieldToggleActor* Switch : Switches)
	{
		if (!IsValid(Switch)) continue;

		Switch->OnFieldActiveChangedNative.AddUObject(this, &ACPFieldDoorActor::HandleSwitchChanged);
	}

	InsideTrigger->OnComponentBeginOverlap.AddDynamic(this, &ACPFieldDoorActor::HandleInsideBeginOverlap);
	InsideTrigger->OnComponentEndOverlap.AddDynamic(this, &ACPFieldDoorActor::HandleInsideEndOverlap);

	RefreshDoor();
}

void ACPFieldDoorActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (ACPFieldToggleActor* Switch : Switches)
	{
		if (!IsValid(Switch)) continue;

		Switch->OnFieldActiveChangedNative.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ACPFieldDoorActor::HandleSwitchChanged(ACPFieldToggleActor* Switch, bool bNowActive)
{
	RefreshDoor();
}

void ACPFieldDoorActor::HandleInsideBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	RefreshDoor();
}

void ACPFieldDoorActor::HandleInsideEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	RefreshDoor();
}

void ACPFieldDoorActor::RefreshDoor()
{
	FTimerManager& TimerManager = GetWorldTimerManager();

	if (AreAllSwitchesActive() || IsPlayerInside())
	{
		TimerManager.ClearTimer(CloseTimerHandle);
		SetDoorOpen(true);

		return;
	}

	// 이미 닫혀 있거나 닫힘이 예약돼 있으면 더 할 일이 없다.
	if (!bDoorOpen || TimerManager.IsTimerActive(CloseTimerHandle))
	{
		return;
	}

	if (CloseDelay > 0.f)
	{
		TimerManager.SetTimer(CloseTimerHandle, this, &ACPFieldDoorActor::TryCloseDoor, CloseDelay, false);
	}
	else
	{
		TryCloseDoor();
	}
}

void ACPFieldDoorActor::TryCloseDoor()
{
	// 기다리는 사이 다시 열 조건이 됐으면 닫지 않는다.
	if (AreAllSwitchesActive() || IsPlayerInside())
	{
		return;
	}

	// 캐릭터가 문 자리에 있으면 끼므로 잠시 뒤 다시 시도한다.
	if (IsPawnInDoorway())
	{
		GetWorldTimerManager().SetTimer(
			CloseTimerHandle, this, &ACPFieldDoorActor::TryCloseDoor, DoorwayRetrySeconds, false);

		return;
	}

	SetDoorOpen(false);
}

void ACPFieldDoorActor::SetDoorOpen(bool bNewOpen)
{
	if (bDoorOpen == bNewOpen) return;

	bDoorOpen = bNewOpen;

	// 움직이는 동안과 열려 있는 동안은 막지 않는다. 다시 막는 것은 다 닫힌 뒤 FinishClosing에서 한다.
	if (bNewOpen)
	{
		DoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetActorTickEnabled(true);

	OnDoorOpenChanged(bNewOpen);
}

void ACPFieldDoorActor::FinishClosing()
{
	// 닫히는 사이 캐릭터가 문 자리에 들어왔으면 끼지 않게 도로 열고 잠시 뒤 다시 닫는다.
	if (IsPawnInDoorway())
	{
		SetDoorOpen(true);

		GetWorldTimerManager().SetTimer(
			CloseTimerHandle, this, &ACPFieldDoorActor::TryCloseDoor, DoorwayRetrySeconds, false);

		return;
	}

	DoorMesh->SetCollisionEnabled(ClosedCollision);
}

void ACPFieldDoorActor::ApplySwing(float Alpha)
{
	// 시작과 끝이 부드럽게 이어지는 보간
	const float SmoothAlpha = Alpha * Alpha * (3.f - 2.f * Alpha);
	const FQuat Swing(FVector::UpVector, FMath::DegreesToRadians(OpenYaw * SmoothAlpha));

	// 경첩을 중심으로 닫힌 자리를 돌린 위치와 회전을 구한다.
	const FVector NewLocation = HingeLocation + Swing.RotateVector(ClosedRelativeLocation - HingeLocation);

	DoorMesh->SetRelativeLocationAndRotation(NewLocation, Swing * ClosedRelativeRotation);
}

bool ACPFieldDoorActor::AreAllSwitchesActive() const
{
	int32 ValidSwitchCount = 0;

	for (const ACPFieldToggleActor* Switch : Switches)
	{
		if (!IsValid(Switch)) continue;

		if (!Switch->IsFieldActive())
		{
			return false;
		}

		++ValidSwitchCount;
	}

	return ValidSwitchCount > 0;
}

bool ACPFieldDoorActor::IsPlayerInside() const
{
	TArray<AActor*> Characters;
	InsideTrigger->GetOverlappingActors(Characters, ACharacter::StaticClass());

	for (const AActor* Actor : Characters)
	{
		const ACharacter* Character = Cast<ACharacter>(Actor);
		if (Character && Character->IsPlayerControlled())
		{
			return true;
		}
	}

	return false;
}

bool ACPFieldDoorActor::IsPawnInDoorway() const
{
	const UWorld* World = GetWorld();
	if (!World) return false;

	// 문 메시는 열리면 자리를 옮기므로, 시작할 때 기억해 둔 닫힌 자리로 검사한다.
	if (!ClosedDoorwayBounds.IsValid) return false;

	return World->OverlapAnyTestByObjectType(
		ClosedDoorwayBounds.GetCenter(),
		FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(ClosedDoorwayBounds.GetExtent()));
}
