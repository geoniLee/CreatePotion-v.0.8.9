// CPWaterRespawnComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CPWaterRespawnComponent.generated.h"

class ACharacter;
class APlayerCameraManager;
class UCPHealthComponent;
class UCPInteractionComponent;
class UPrimitiveComponent;
struct FHitResult;

// 물(강·호수·바다)에 일정 깊이 이상 빠지면 화면을 어둡게 한 뒤 가장 가까운 복귀 지점으로 옮기는 플레이어 컴포넌트
UCLASS(ClassGroup = (Character), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPWaterRespawnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCPWaterRespawnComponent();

	// 페이드 아웃 시작부터 페이드 인이 끝날 때까지 true
	UFUNCTION(BlueprintPure, Category = "WaterRespawn")
	bool IsReturning() const { return bReturning; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// 캡슐이 물 충돌체와 겹치기 시작하면 깊이 검사를 켠다
	UFUNCTION()
	void HandleCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 깊이 검사 반복 타이머를 켠다(이미 켜져 있으면 유지)
	void StartDepthCheck();
	// 잠긴 깊이를 재고 기준을 넘으면 복귀를 시작한다. 물 밖이면 타이머를 끈다
	void CheckWaterDepth();
	// 캡슐 바닥이 수면 아래로 들어간 깊이(cm). 겹친 물이 없으면 -1
	float GetSubmergedDepth() const;
	// 물 충돌 프로필을 쓰는 컴포넌트인지
	static bool IsWaterComponent(const UPrimitiveComponent* Component);
	// 수평 거리로 가장 가까운 복귀 지점(태그 ReturnPointTag)
	AActor* FindNearestReturnPoint(const FVector& FromLocation) const;

	// 입력을 잠그고 페이드 아웃을 시작한다
	void BeginReturn(AActor* ReturnPoint);
	// 화면이 다 어두워진 순간 복귀 지점으로 옮긴다
	void HandleFadeOutFinished();
	// 잠금을 풀고 페이드 인을 시작한다
	void StartFadeIn();
	// 복귀 상태를 끝내고 물속에 남았는지 다시 검사한다
	void FinishReturn();
	// 지점 위치·방향으로 순간이동하고 남은 이동값을 비운다
	void TeleportToReturnPoint(const AActor* ReturnPoint);
	// 이동 입력·상호작용 잠금을 푼다(걸린 경우에만)
	void ReleaseLocks();
	// 물 밖 지면에 서 있는 동안 마지막 위치를 기록한다
	void RecordGroundLocation();
	// 소유 플레이어의 카메라 매니저
	APlayerCameraManager* GetCameraManager() const;

	// 복귀 지점으로 쓸 액터의 태그(TargetPoint의 Actor Tags에 넣는다)
	UPROPERTY(EditAnywhere, Category = "WaterRespawn")
	FName ReturnPointTag = TEXT("WaterRespawn");

	// 캡슐 바닥이 수면 아래로 이만큼 들어가면 복귀한다
	UPROPERTY(EditAnywhere, Category = "WaterRespawn", meta = (ClampMin = "0", Units = "cm"))
	float SubmergedDepthToReturn = 100.f;

	// 물과 겹친 동안 깊이를 재는 간격
	UPROPERTY(EditAnywhere, Category = "WaterRespawn", meta = (ClampMin = "0.02", Units = "s"))
	float DepthCheckInterval = 0.1f;

	// 수면을 찾을 때 캡슐 윗면에서 더 올라가 선을 긋는 높이
	UPROPERTY(EditAnywhere, Category = "WaterRespawn", meta = (ClampMin = "0", Units = "cm"))
	float SurfaceSearchHeight = 2000.f;

	// 화면이 검게 되기까지 걸리는 시간
	UPROPERTY(EditAnywhere, Category = "WaterRespawn|Fade", meta = (ClampMin = "0", Units = "s"))
	float FadeOutDuration = 0.5f;

	// 이동한 뒤 검은 화면을 유지하는 시간
	UPROPERTY(EditAnywhere, Category = "WaterRespawn|Fade", meta = (ClampMin = "0", Units = "s"))
	float BlackHoldDuration = 1.f;

	// 검은 화면에서 다시 밝아지기까지 걸리는 시간
	UPROPERTY(EditAnywhere, Category = "WaterRespawn|Fade", meta = (ClampMin = "0", Units = "s"))
	float FadeInDuration = 1.f;

	// 복귀 지점 위로 띄워 놓는 여유 높이(바닥 겹침 방지)
	UPROPERTY(EditAnywhere, Category = "WaterRespawn", meta = (ClampMin = "0", Units = "cm"))
	float ReturnHeightOffset = 5.f;

	// 마지막 지면 위치를 기록하는 간격
	UPROPERTY(EditAnywhere, Category = "WaterRespawn", meta = (ClampMin = "0.05", Units = "s"))
	float GroundRecordInterval = 0.25f;

	// 복귀 시 캐릭터와 카메라를 지점의 방향으로 돌릴지(끄면 빠지기 직전 방향 유지)
	UPROPERTY(EditAnywhere, Category = "WaterRespawn")
	bool bResetControlRotation = false;

	// 소유 캐릭터
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter;

	// 사망 중 복귀를 막는 데 쓰는 체력 컴포넌트
	UPROPERTY(Transient)
	TObjectPtr<UCPHealthComponent> HealthComponent;

	// 복귀 중 상호작용을 막는 데 쓰는 상호작용 컴포넌트
	UPROPERTY(Transient)
	TObjectPtr<UCPInteractionComponent> InteractionComponent;

	// 페이드 아웃이 끝나면 옮겨 갈 지점
	TWeakObjectPtr<AActor> PendingReturnPoint;

	// 깊이 검사 반복 타이머
	FTimerHandle DepthCheckTimerHandle;

	// 페이드 단계 진행 타이머
	FTimerHandle ReturnTimerHandle;

	// 지면 위치 기록 반복 타이머
	FTimerHandle GroundRecordTimerHandle;

	// 물에 들어가기 전 마지막으로 물 밖 지면에 서 있던 위치(복귀 지점 선택 기준)
	FVector LastGroundLocation = FVector::ZeroVector;

	// LastGroundLocation이 기록됐는지
	bool bHasLastGroundLocation = false;

	// 복귀 진행 중인지
	bool bReturning = false;

	// 이 컴포넌트가 이동 입력을 잠갔는지(짝 맞춤용)
	bool bMoveInputLocked = false;

	// 이 컴포넌트가 상호작용을 잠갔는지
	bool bInteractionBlocked = false;

	// 복귀 지점 없음 경고를 이미 남겼는지
	bool bWarnedNoReturnPoint = false;
};
