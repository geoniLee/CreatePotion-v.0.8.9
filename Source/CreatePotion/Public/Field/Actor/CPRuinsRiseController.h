#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPRuinsRiseController.generated.h"

class ACPRuinsMovingObstacle;
class ACPRuinsOfferingBowl;
class ALevelSequenceActor;
class UCPFieldStateIdComponent;
class ULevelSequencePlayer;

// 봉헌 그릇이 모두 채워지면 유적 상승 시퀀스를 한 번 재생하고, 그 전후의 코스 상태를 맞춘다.
UCLASS()
class CREATEPOTION_API ACPRuinsRiseController : public AActor
{
	GENERATED_BODY()

public:
	ACPRuinsRiseController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 그릇 하나가 채워질 때마다 불린다. 모두 채워졌으면 상승을 시작한다.
	void NotifyBowlFilled();

	// 시퀀스 재생이 끝나면 코스를 움직이는 상태로 바꾼다.
	UFUNCTION()
	void HandleRiseFinished();

	// 코스를 시퀀스 0프레임(묻힌 상태)에 두고 장애물과 대기 액터를 멈춘다.
	void EnterBuriedState();

	// 장애물 왕복과 대기 액터를 켠다.
	void ActivateCourse();

	// 제단 입구를 막던 바위를 숨기고 충돌을 꺼 나가는 통로를 연다.
	void OpenAltarExit();

	// 대기 액터를 숨기거나 다시 보인다. 캐릭터는 이동과 AI 판단도 함께 멈추거나 재개한다.
	static void SetDormant(AActor* Actor, bool bDormant);

	// 맵의 시퀀스 액터에서 플레이어를 얻는다.
	ULevelSequencePlayer* GetRisePlayer() const;

	// 채워야 하는 봉헌 그릇들.
	UPROPERTY(EditInstanceOnly, Category = "Ruins|Rise")
	TArray<TObjectPtr<ACPRuinsOfferingBowl>> Bowls;

	// 재생할 상승 시퀀스 액터(LSA_RuinsRise).
	UPROPERTY(EditInstanceOnly, Category = "Ruins|Rise")
	TObjectPtr<ALevelSequenceActor> RiseSequence;

	// 상승 전후로 왕복을 멈추고 켤 장애물들.
	UPROPERTY(EditInstanceOnly, Category = "Ruins|Rise")
	TArray<TObjectPtr<ACPRuinsMovingObstacle>> Obstacles;

	// 상승이 끝날 때까지 숨겨 둘 액터들(순찰자, 텍스트 안내).
	UPROPERTY(EditInstanceOnly, Category = "Ruins|Rise")
	TArray<TObjectPtr<AActor>> DormantActors;

	// 상승이 시작되면 치워서 제단에서 나가는 통로를 여는 입구 쪽 바위들.
	UPROPERTY(EditInstanceOnly, Category = "Ruins|Rise")
	TArray<TObjectPtr<AActor>> AltarExitBlockers;

	// 상승 완료를 저장하는 키를 만든다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Rise")
	TObjectPtr<UCPFieldStateIdComponent> StateIdComponent;

	// 이번 실행에서 상승을 시작했는지 여부.
	bool bRiseStarted = false;
};
