#include "Field/Actor/CPRuinsRiseController.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Field/Actor/CPRuinsMovingObstacle.h"
#include "Field/Actor/CPRuinsOfferingBowl.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Resource/System/CPResourceStateSubsystem.h"

ACPRuinsRiseController::ACPRuinsRiseController()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ACPRuinsRiseController::BeginPlay()
{
	Super::BeginPlay();

	for (ACPRuinsOfferingBowl* Bowl : Bowls)
	{
		if (Bowl)
		{
			Bowl->OnFilled.AddUObject(this, &ACPRuinsRiseController::NotifyBowlFilled);
		}
	}

	// 이미 솟아오른 저장이면 맵에 놓인 최종 위치 그대로 시작한다.
	if (IsRiseSaved())
	{
		bRiseStarted = true;
		return;
	}

	EnterBuriedState();
}

void ACPRuinsRiseController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (ACPRuinsOfferingBowl* Bowl : Bowls)
	{
		if (Bowl)
		{
			Bowl->OnFilled.RemoveAll(this);
		}
	}

	if (ULevelSequencePlayer* Player = GetRisePlayer())
	{
		Player->OnFinished.RemoveDynamic(this, &ACPRuinsRiseController::HandleRiseFinished);
	}

	Super::EndPlay(EndPlayReason);
}

void ACPRuinsRiseController::PostActorCreated()
{
	Super::PostActorCreated();

	if (!RiseId.IsValid())
	{
		RiseId = FGuid::NewGuid();
	}
}

void ACPRuinsRiseController::PostEditImport()
{
	Super::PostEditImport();

	RiseId = FGuid::NewGuid();
}

void ACPRuinsRiseController::NotifyBowlFilled()
{
	if (bRiseStarted) return;

	for (const ACPRuinsOfferingBowl* Bowl : Bowls)
	{
		if (!Bowl || !Bowl->IsFilled()) return;
	}

	bRiseStarted = true;
	SaveRise();

	ULevelSequencePlayer* Player = GetRisePlayer();
	if (!Player)
	{
		ActivateCourse();
		return;
	}

	Player->SetDisableCameraCuts(false);
	Player->OnFinished.AddUniqueDynamic(this, &ACPRuinsRiseController::HandleRiseFinished);
	Player->Play();
}

void ACPRuinsRiseController::HandleRiseFinished()
{
	if (ULevelSequencePlayer* Player = GetRisePlayer())
	{
		Player->OnFinished.RemoveDynamic(this, &ACPRuinsRiseController::HandleRiseFinished);
	}

	ActivateCourse();
}

void ACPRuinsRiseController::EnterBuriedState()
{
	for (ACPRuinsMovingObstacle* Obstacle : Obstacles)
	{
		if (Obstacle)
		{
			Obstacle->SetRuinsMovementActive(false);
		}
	}

	for (AActor* Actor : DormantActors)
	{
		SetDormant(Actor, true);
	}

	// 0프레임 키가 모든 조각을 땅속에 둔다. 정지 상태에서 화면을 가져가지 않게 카메라 컷은 끈다.
	if (ULevelSequencePlayer* Player = GetRisePlayer())
	{
		Player->SetDisableCameraCuts(true);
		Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(FFrameTime(0), EUpdatePositionMethod::Jump));
	}
}

void ACPRuinsRiseController::ActivateCourse()
{
	for (ACPRuinsMovingObstacle* Obstacle : Obstacles)
	{
		if (Obstacle)
		{
			Obstacle->SetRuinsMovementActive(true);
		}
	}

	for (AActor* Actor : DormantActors)
	{
		SetDormant(Actor, false);
	}
}

void ACPRuinsRiseController::SetDormant(AActor* Actor, bool bDormant)
{
	if (!IsValid(Actor)) return;

	Actor->SetActorHiddenInGame(bDormant);
	Actor->SetActorEnableCollision(!bDormant);

	ACharacter* Character = Cast<ACharacter>(Actor);
	if (!Character) return;

	// 발판이 묻혀 있는 동안 떨어지거나 순찰하지 않게 한다.
	Character->GetCharacterMovement()->SetComponentTickEnabled(!bDormant);

	const AAIController* AIController = Cast<AAIController>(Character->GetController());
	UBrainComponent* Brain = AIController ? AIController->GetBrainComponent() : nullptr;
	if (!Brain) return;

	if (bDormant)
	{
		Brain->PauseLogic(TEXT("Ruins buried"));
	}
	else
	{
		Brain->ResumeLogic(TEXT("Ruins risen"));
	}
}

ULevelSequencePlayer* ACPRuinsRiseController::GetRisePlayer() const
{
	return RiseSequence ? RiseSequence->GetSequencePlayer() : nullptr;
}

FCPResourceNodeKey ACPRuinsRiseController::MakeStateKey() const
{
	FCPResourceNodeKey Key;
	Key.LevelId = FName(UGameplayStatics::GetCurrentLevelName(this, true));
	Key.SpawnerId = RiseId;
	Key.SlotIndex = 0;
	return Key;
}

bool ACPRuinsRiseController::IsRiseSaved() const
{
	const UGameInstance* GI = GetGameInstance();
	const UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	const FCPResourceNodeKey Key = MakeStateKey();
	const FCPResourceNodeState* SavedState = StateSubsystem && Key.IsValid() ? StateSubsystem->FindState(Key) : nullptr;
	return SavedState && SavedState->RespawnAt == MAX_int64;
}

void ACPRuinsRiseController::SaveRise()
{
	UGameInstance* GI = GetGameInstance();
	UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	const FCPResourceNodeKey Key = MakeStateKey();
	if (StateSubsystem && Key.IsValid())
	{
		StateSubsystem->GetOrCreateState(Key).RespawnAt = MAX_int64;
	}
}
