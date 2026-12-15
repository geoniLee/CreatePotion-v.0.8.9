#include "Field/Actor/CPQuestObstacleController.h"

#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Field/Component/CPFieldStateIdComponent.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Quest/QuestManager.h"

ACPQuestObstacleController::ACPQuestObstacleController()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	StateIdComponent = CreateDefaultSubobject<UCPFieldStateIdComponent>(TEXT("StateId"));
}

void ACPQuestObstacleController::BeginPlay()
{
	Super::BeginPlay();

	// 이미 치운 저장이면 연출 없이 치운 상태로 시작한다.
	if (StateIdComponent->IsPermanentlyDone())
	{
		bClearStarted = true;
		ClearObstacles();
		return;
	}

	if (QuestID.IsNone()) return;

	const UGameInstance* GI = GetGameInstance();
	UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return;

	// 이 컨트롤러를 놓기 전에 퀘스트를 끝낸 저장이면 연출 없이 치운다.
	if (QuestManager->GetQuestState(QuestID) == EQuestState::Completed)
	{
		bClearStarted = true;
		StateIdComponent->MarkPermanentlyDone();
		ClearObstacles();
		return;
	}

	QuestManager->OnQuestUpdated.AddUniqueDynamic(this, &ACPQuestObstacleController::HandleQuestUpdated);
}

void ACPQuestObstacleController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const UGameInstance* GI = GetGameInstance();
	if (UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr)
	{
		QuestManager->OnQuestUpdated.RemoveDynamic(this, &ACPQuestObstacleController::HandleQuestUpdated);
	}

	if (ULevelSequencePlayer* Player = GetClearPlayer())
	{
		Player->OnFinished.RemoveDynamic(this, &ACPQuestObstacleController::HandleSequenceFinished);
	}

	Super::EndPlay(EndPlayReason);
}

void ACPQuestObstacleController::HandleQuestUpdated(FName UpdatedQuestID, EQuestState NewState)
{
	if (bClearStarted || UpdatedQuestID != QuestID || NewState != EQuestState::Completed) return;

	StartClearing();
}

void ACPQuestObstacleController::StartClearing()
{
	bClearStarted = true;

	// 연출 도중 저장·종료해도 다음에는 치운 상태로 시작하도록 먼저 기록한다.
	StateIdComponent->MarkPermanentlyDone();

	const UGameInstance* GI = GetGameInstance();
	if (UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr)
	{
		QuestManager->OnQuestUpdated.RemoveDynamic(this, &ACPQuestObstacleController::HandleQuestUpdated);
	}

	ULevelSequencePlayer* Player = GetClearPlayer();
	if (!Player)
	{
		ClearObstacles();
		return;
	}

	Player->OnFinished.AddUniqueDynamic(this, &ACPQuestObstacleController::HandleSequenceFinished);
	Player->Play();
}

void ACPQuestObstacleController::HandleSequenceFinished()
{
	if (ULevelSequencePlayer* Player = GetClearPlayer())
	{
		Player->OnFinished.RemoveDynamic(this, &ACPQuestObstacleController::HandleSequenceFinished);
	}

	ClearObstacles();
}

void ACPQuestObstacleController::ClearObstacles()
{
	for (AActor* Actor : ObstacleActors)
	{
		if (!IsValid(Actor)) continue;

		Actor->SetActorHiddenInGame(true);
		Actor->SetActorEnableCollision(false);
	}
}

ULevelSequencePlayer* ACPQuestObstacleController::GetClearPlayer() const
{
	return ClearSequence ? ClearSequence->GetSequencePlayer() : nullptr;
}
