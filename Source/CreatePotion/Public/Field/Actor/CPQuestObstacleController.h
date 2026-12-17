#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Quest/QuestTypes.h"
#include "CPQuestObstacleController.generated.h"

class ALevelSequenceActor;
class UCPFieldStateIdComponent;
class ULevelSequencePlayer;

// 지정한 퀘스트가 완료되면 연출 시퀀스를 한 번 재생하고, 길을 막던 액터를 영구히 치운다.
UCLASS()
class CREATEPOTION_API ACPQuestObstacleController : public AActor
{
	GENERATED_BODY()

public:
	ACPQuestObstacleController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 퀘스트 상태가 바뀔 때마다 불린다. 지정한 퀘스트가 완료되면 연출을 시작한다.
	UFUNCTION()
	void HandleQuestUpdated(FName UpdatedQuestID, EQuestState NewState);

	// 완료를 기록하고 시퀀스를 재생한다. 시퀀스가 없으면 바로 치운다.
	void StartClearing();

	// 시퀀스 재생이 끝나면 장애물을 치운다.
	UFUNCTION()
	void HandleSequenceFinished();

	// 장애물 액터를 숨기고 충돌을 끈다.
	void ClearObstacles();

	// 맵의 시퀀스 액터에서 플레이어를 얻는다.
	ULevelSequencePlayer* GetClearPlayer() const;

	// 잡고 있던 퀘스트 완료 연출 재생 표시를 푼다. 잡고 있지 않으면 아무 일도 하지 않는다.
	void ReleaseCompletionCinematic();

	// 완료되면 장애물이 사라지는 퀘스트 Id. 비어 있으면 아무 일도 하지 않는다.
	UPROPERTY(EditInstanceOnly, Category = "Quest Obstacle")
	FName QuestID;

	// 완료 순간 재생할 연출 시퀀스 액터
	UPROPERTY(EditInstanceOnly, Category = "Quest Obstacle")
	TObjectPtr<ALevelSequenceActor> ClearSequence;

	// 완료 뒤 숨기고 충돌을 끌 장애물 액터들
	UPROPERTY(EditInstanceOnly, Category = "Quest Obstacle")
	TArray<TObjectPtr<AActor>> ObstacleActors;

	// 장애물 제거 완료를 저장하는 키를 만든다.
	UPROPERTY(VisibleAnywhere, Category = "Quest Obstacle")
	TObjectPtr<UCPFieldStateIdComponent> StateIdComponent;

	// 이번 실행에서 제거를 시작했는지 여부
	bool bClearStarted = false;

	// 퀘스트 매니저에 완료 연출 재생 표시를 잡고 있는지 여부
	bool bHoldingCompletionCinematic = false;
};
