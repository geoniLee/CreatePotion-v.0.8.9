#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Resource/CPResourceType.h"
#include "CPRuinsRiseController.generated.h"

class ACPRuinsMovingObstacle;
class ACPRuinsOfferingBowl;
class ALevelSequenceActor;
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

	// 처음 배치할 때 저장 키로 쓸 고유 Id를 만든다.
	virtual void PostActorCreated() override;

	// 복제한 액터가 원본과 같은 Id를 쓰지 않게 새로 만든다.
	virtual void PostEditImport() override;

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

	// 대기 액터를 숨기거나 다시 보인다. 캐릭터는 이동과 AI 판단도 함께 멈추거나 재개한다.
	static void SetDormant(AActor* Actor, bool bDormant);

	// 맵의 시퀀스 액터에서 플레이어를 얻는다.
	ULevelSequencePlayer* GetRisePlayer() const;

	// 상태 서브시스템에서 상승 완료를 가리키는 키를 만든다.
	FCPResourceNodeKey MakeStateKey() const;

	// 상승을 시작한 적이 있다고 저장되어 있는지 확인한다.
	bool IsRiseSaved() const;

	// 상승 시작을 저장한다.
	void SaveRise();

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

	// 저장 키로 쓰는 고유 Id.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Rise")
	FGuid RiseId;

	// 이번 실행에서 상승을 시작했는지 여부.
	bool bRiseStarted = false;
};
