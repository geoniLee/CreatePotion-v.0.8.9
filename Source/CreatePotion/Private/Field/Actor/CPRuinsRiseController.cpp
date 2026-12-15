#include "Field/Actor/CPRuinsRiseController.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/SceneComponent.h"
#include "Field/Actor/CPRuinsMovingObstacle.h"
#include "Field/Actor/CPRuinsOfferingBowl.h"
#include "Field/Component/CPFieldStateIdComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"

ACPRuinsRiseController::ACPRuinsRiseController()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	StateIdComponent = CreateDefaultSubobject<UCPFieldStateIdComponent>(TEXT("StateId"));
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
	if (StateIdComponent->IsPermanentlyDone())
	{
		bRiseStarted = true;
		OpenAltarExit();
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

void ACPRuinsRiseController::NotifyBowlFilled()
{
	if (bRiseStarted) return;

	for (const ACPRuinsOfferingBowl* Bowl : Bowls)
	{
		if (!Bowl || !Bowl->IsFilled()) return;
	}

	bRiseStarted = true;
	StateIdComponent->MarkPermanentlyDone();

	// 유적이 떠오르기 시작할 때 입구 바위를 치워, 연출이 끝나면 걸어서 나갈 수 있게 한다.
	OpenAltarExit();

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

void ACPRuinsRiseController::OpenAltarExit()
{
	for (AActor* Blocker : AltarExitBlockers)
	{
		if (!IsValid(Blocker)) continue;

		Blocker->SetActorHiddenInGame(true);
		Blocker->SetActorEnableCollision(false);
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
