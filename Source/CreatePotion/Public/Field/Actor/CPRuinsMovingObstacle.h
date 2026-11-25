#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "TimerManager.h"
#include "CPRuinsMovingObstacle.generated.h"

class UBoxComponent;
class UInterpToMovementComponent;
class UMaterialInterface;
class UStaticMeshComponent;
struct FGameplayEventData;

// 유적의 왕복 장애물로, 플레이어를 밀어내고 설정에 따라 Freeze로 멈춘다.
UCLASS()
class CREATEPOTION_API ACPRuinsMovingObstacle : public ACPBaseFieldActor
{
	GENERATED_BODY()

public:
	ACPRuinsMovingObstacle();

	// 유적 상승 연출 동안 왕복을 멈추고, 다시 켤 때는 첫 위치부터 시작한다.
	void SetRuinsMovementActive(bool bActive);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// 발판 위에서 떠나는 캐릭터에 왕복 속도를 전달하지 않는다.
	virtual void Tick(float DeltaSeconds) override;

private:
	// 플레이어 캡슐이 처음 닿으면 이동 방향으로 밀어낸다.
	UFUNCTION()
	void HandlePawnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 얼 때 이미 안에 있던 캐릭터가 빠져나오면 장애물을 막는 상태로 바꾼다.
	UFUNCTION()
	void HandlePawnEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex);

	// 포션이 보낸 Freeze 이벤트를 받아 현재 위치에서 왕복 이동을 일시 중지한다.
	void HandleFreezeEvent(FGameplayTag EventTag, const FGameplayEventData* EventData);

	// 얼음이 풀리면 정지했던 왕복 이동과 평소 충돌을 복원한다.
	void ResumeMovement();

	// 안에 캐릭터가 없을 때만 얼어 있는 장애물이 플레이어를 막게 한다.
	void UpdateFrozenCollision();

	// 정적 지형과 포션을 막고, 움직이는 동안 플레이어와 겹침을 감지한다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Obstacle")
	TObjectPtr<UBoxComponent> ObstacleCollision;

	// 장애물 외형과 결빙 머티리얼을 표시한다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Obstacle")
	TObjectPtr<UStaticMeshComponent> ObstacleMesh;

	// 레벨 인스턴스에 지정한 두 점 사이를 왕복한다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Obstacle")
	TObjectPtr<UInterpToMovementComponent> ObstacleMovement;

	// 접촉 시 덮어쓸 수평 속도다.
	UPROPERTY(EditAnywhere, Category = "Ruins|Knockback", meta = (ClampMin = "0", Units = "cm/s"))
	float KnockbackSpeed = 600.f;

	// 지면에서 제동되기 전에 몸을 띄울 때 사용할 수직 속도다.
	UPROPERTY(EditAnywhere, Category = "Ruins|Knockback", meta = (ClampMin = "0", Units = "cm/s"))
	float KnockbackUpSpeed = 220.f;

	// 왕복 중에도 플레이어가 위에 올라설 수 있는 발판으로 사용한다.
	UPROPERTY(EditAnywhere, Category = "Ruins|Obstacle")
	bool bWalkablePlatform = false;

	// 양수일 때 Freeze를 받아 지정된 시간 동안 정지한다.
	UPROPERTY(EditAnywhere, Category = "Ruins|Freeze", meta = (ClampMin = "0", Units = "s"))
	float FreezeDuration = 0.f;

	// 얼어 있는 동안 첫 번째 슬롯에 표시할 머티리얼이다.
	UPROPERTY(EditAnywhere, Category = "Ruins|Freeze")
	TObjectPtr<UMaterialInterface> FrozenMaterial;

	// 해동할 때 복원할 첫 번째 머티리얼이다.
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> OriginalMaterial;

	// ASC에 등록하고 제거할 Freeze 이벤트 필터와 구독 핸들이다.
	FGameplayTagContainer FreezeEventTags;
	FDelegateHandle FreezeEventHandle;

	// 해동 시점과 현재 결빙 여부를 관리한다.
	FTimerHandle FreezeTimer;
};
