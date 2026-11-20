#include "Field/Actor/CPFieldDoorActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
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
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Root);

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

void ACPFieldDoorActor::BeginPlay()
{
	Super::BeginPlay();

	ClosedCollision = DoorMesh->GetCollisionEnabled();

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

	DoorMesh->SetCollisionEnabled(bNewOpen ? ECollisionEnabled::NoCollision : ClosedCollision);
	DoorMesh->SetVisibility(!bNewOpen, true);

	OnDoorOpenChanged(bNewOpen);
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

	const FBox DoorBounds = DoorMesh->Bounds.GetBox();

	return World->OverlapAnyTestByObjectType(
		DoorBounds.GetCenter(),
		FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(DoorBounds.GetExtent()));
}
