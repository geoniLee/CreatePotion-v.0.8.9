#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPFieldDoorActor.generated.h"

class ACPFieldToggleActor;
class UBoxComponent;
class UStaticMeshComponent;

// 연결된 스위치가 모두 켜져 있는 동안 열리는 문. 안쪽에 있는 플레이어에게는 항상 열린다.
UCLASS()
class CREATEPOTION_API ACPFieldDoorActor : public AActor
{
	GENERATED_BODY()

public:
	ACPFieldDoorActor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 문이 열리거나 닫힌 직후 부른다. 여닫는 연출과 소리를 Blueprint에서 붙인다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Door")
	void OnDoorOpenChanged(bool bNowOpen);

private:
	// 연결된 스위치의 켜짐/꺼짐이 바뀌었을 때 문 상태를 다시 정한다.
	void HandleSwitchChanged(ACPFieldToggleActor* Switch, bool bNowActive);

	// 플레이어가 안쪽 영역에 들어왔을 때 문 상태를 다시 정한다.
	UFUNCTION()
	void HandleInsideBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 플레이어가 안쪽 영역에서 나갔을 때 문 상태를 다시 정한다.
	UFUNCTION()
	void HandleInsideEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 열 조건이면 바로 열고, 아니면 CloseDelay 뒤에 닫도록 예약한다.
	void RefreshDoor();

	// 닫을 수 있는지 다시 확인하고 닫는다. 문 자리에 캐릭터가 있으면 잠시 뒤 다시 시도한다.
	void TryCloseDoor();

	// 문 메시의 충돌과 표시를 바꾸고 Blueprint에 알린다. 값이 같으면 아무 일도 하지 않는다.
	void SetDoorOpen(bool bNewOpen);

	// 연결된 스위치가 하나 이상 있고 모두 켜져 있는지 돌려준다.
	bool AreAllSwitchesActive() const;

	// 플레이어가 안쪽 영역에 있는지 돌려준다.
	bool IsPlayerInside() const;

	// 문 메시 자리에 캐릭터가 겹쳐 있는지 돌려준다.
	bool IsPawnInDoorway() const;

protected:
	// 루트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<USceneComponent> Root;

	// 닫혀 있을 때 길을 막는 메시
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	// 문 안쪽에 두는 영역. 플레이어가 이 안에 있으면 스위치와 관계없이 문이 열린다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UBoxComponent> InsideTrigger;

	// 이 문을 여는 스위치. 모두 켜져 있어야 열린다. 레벨에 놓은 액터를 지정한다.
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Door")
	TArray<TObjectPtr<ACPFieldToggleActor>> Switches;

	// 열 조건이 풀린 뒤 문이 닫힐 때까지의 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.0", Units = "s"))
	float CloseDelay = 0.f;

private:
	// 문이 열려 있는지 여부
	bool bDoorOpen = false;

	// 닫혀 있을 때의 문 메시 충돌 설정
	ECollisionEnabled::Type ClosedCollision = ECollisionEnabled::QueryAndPhysics;

	// 닫힘 예약 타이머
	FTimerHandle CloseTimerHandle;
};
