#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPRuinsSlimeExit.generated.h"

class UBoxComponent;

// 점액 회랑 출구를 밟은 플레이어의 Slime 변신을 끝낸다.
UCLASS()
class CREATEPOTION_API ACPRuinsSlimeExit : public AActor
{
	GENERATED_BODY()

public:
	ACPRuinsSlimeExit();

protected:
	virtual void BeginPlay() override;

private:
	// 출구 영역에 들어온 플레이어의 활성 Slime 능력만 취소한다.
	UFUNCTION()
	void HandleExitOverlap(AActor* OverlappedActor, AActor* OtherActor);

	// 모든 장애물을 지나 도착하는 안전대의 겹침 범위다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Slime Exit")
	TObjectPtr<UBoxComponent> ExitTrigger;
};
