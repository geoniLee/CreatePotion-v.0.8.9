#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPFieldDoorActor.generated.h"

class ACPFieldToggleActor;
class UBoxComponent;
class UStaticMeshComponent;

// 연결된 스위치가 모두 켜져 있는 동안 열리는 문. 안쪽에 있는 플레이어에게는 항상 열린다.
// 열릴 때는 문 메시의 한쪽 끝을 경첩 삼아 돌고, 닫힐 때는 되돌아온다.
UCLASS()
class CREATEPOTION_API ACPFieldDoorActor : public AActor
{
	GENERATED_BODY()

public:
	ACPFieldDoorActor();

	// 여닫는 동안 문 메시를 경첩을 축으로 돌린다. 다 움직이면 스스로 꺼진다.
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 문이 열리기 시작하거나 닫히기 시작할 때 부른다. 소리 같은 추가 연출을 Blueprint에서 붙인다.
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

	// 열림/닫힘을 바꾸고 문이 움직이기 시작하게 한다. 값이 같으면 아무 일도 하지 않는다.
	void SetDoorOpen(bool bNewOpen);

	// 닫히는 움직임이 끝났을 때 부른다. 문 자리가 비어 있으면 다시 막고, 캐릭터가 있으면 도로 연다.
	void FinishClosing();

	// 열린 정도(0은 닫힘, 1은 다 열림)에 맞게 문 메시를 경첩을 축으로 돌려 놓는다.
	void ApplySwing(float Alpha);

	// 연결된 스위치가 하나 이상 있고 모두 켜져 있는지 돌려준다.
	bool AreAllSwitchesActive() const;

	// 플레이어가 안쪽 영역에 있는지 돌려준다.
	bool IsPlayerInside() const;

	// 문이 닫혔을 때 차지하는 자리에 캐릭터가 겹쳐 있는지 돌려준다.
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

	// 열 조건이 풀린 뒤 문이 닫히기 시작할 때까지의 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.0", Units = "s"))
	float CloseDelay = 0.f;

	// 다 열렸을 때 경첩을 축으로 돈 각도. 경첩은 문 메시의 -Y쪽 끝이고, 음수면 문 바깥(+X)으로 열린다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "-170.0", ClampMax = "170.0", Units = "deg"))
	float OpenYaw = -90.f;

	// 다 열리거나 다 닫히는 데 걸리는 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = "0.0", Units = "s"))
	float SwingDuration = 1.5f;

private:
	// 문이 열려 있거나 열리는 중인지 여부
	bool bDoorOpen = false;

	// 열린 정도. 0은 닫힘, 1은 다 열림
	float OpenAlpha = 0.f;

	// 닫혀 있을 때의 문 메시 충돌 설정
	ECollisionEnabled::Type ClosedCollision = ECollisionEnabled::QueryAndPhysics;

	// 닫혀 있을 때의 문 메시 상대 위치
	FVector ClosedRelativeLocation = FVector::ZeroVector;

	// 닫혀 있을 때의 문 메시 상대 회전
	FQuat ClosedRelativeRotation = FQuat::Identity;

	// 경첩의 위치(루트 기준)
	FVector HingeLocation = FVector::ZeroVector;

	// 문이 닫혔을 때 차지하는 자리(월드 기준)
	FBox ClosedDoorwayBounds = FBox(ForceInit);

	// 닫힘 예약 타이머
	FTimerHandle CloseTimerHandle;
};
