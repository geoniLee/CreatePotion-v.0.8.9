#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPFieldToggleActor.h"
#include "CPFieldMovingPlatformActor.generated.h"

class UStaticMeshComponent;

// 정해진 포션을 맞으면 발판이 나타나 지점들을 차례로 지나가는 필드 액터. 민들레 발판에 쓴다.
UCLASS()
class CREATEPOTION_API ACPFieldMovingPlatformActor : public ACPFieldToggleActor
{
	GENERATED_BODY()

public:
	ACPFieldMovingPlatformActor();

	// 켜진 동안 발판을 경로 위의 현재 위치로 옮긴다.
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

	// 켜지는 순간 발판을 첫 지점으로 되돌리고 진행 시간을 0으로 한다.
	virtual void HandleFieldActiveChanged(bool bNowActive) override;

private:
	// 지점마다 첫 지점부터의 누적 거리를 계산해 둔다.
	void CachePathDistances();

	// 경로를 따라 간 거리에 해당하는 위치(액터 기준)를 돌려준다.
	FVector GetPathLocation(float Distance) const;

protected:
	// 움직이는 발판. 켜진 동안에만 보이고 막는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MovingPlatform")
	TObjectPtr<UStaticMeshComponent> PlatformMesh;

	// 발판이 지나가는 지점(액터 기준 위치). 첫 지점에서 나타나 마지막 지점에서 멈춘다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MovingPlatform", meta = (MakeEditWidget = true))
	TArray<FVector> PathPoints;

	// 나타난 뒤 움직이기 전에 첫 지점에서 기다리는 시간. 올라탈 시간이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MovingPlatform", meta = (ClampMin = "0.0", Units = "s"))
	float StartDelay = 1.5f;

	// 첫 지점에서 마지막 지점까지 가는 데 걸리는 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MovingPlatform", meta = (ClampMin = "0.1", Units = "s"))
	float TravelDuration = 10.f;

	// 마지막 지점에 도착한 뒤 사라지기 전까지 머무는 시간. 내릴 시간이다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MovingPlatform", meta = (ClampMin = "0.0", Units = "s"))
	float EndHoldDuration = 3.f;

private:
	// 지점마다 첫 지점부터의 누적 거리
	TArray<float> PointDistances;

	// 켜진 뒤 지난 시간
	float MoveElapsed = 0.f;
};
