#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPFieldToggleActor.h"
#include "CPFieldPressurePlateActor.generated.h"

class UBoxComponent;

// 정해진 상태의 캐릭터가 올라서 있는 동안 켜지는 발판. 무게 발판에 쓴다.
UCLASS()
class CREATEPOTION_API ACPFieldPressurePlateActor : public ACPFieldToggleActor
{
	GENERATED_BODY()

public:
	ACPFieldPressurePlateActor();

protected:
	virtual void BeginPlay() override;

private:
	// 캐릭터가 발판 위에 올라왔을 때 눌림 여부를 다시 본다.
	UFUNCTION()
	void HandlePlateBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 캐릭터가 발판에서 내려갔을 때 눌림 여부를 다시 본다.
	UFUNCTION()
	void HandlePlateEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 올라선 캐릭터의 상태를 보고 켜짐/꺼짐을 맞춘다. 올라선 캐릭터가 있는 동안 주기적으로 다시 부른다.
	void RefreshPressed();

protected:
	// 발판 윗면에 두는 판정 영역
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PressurePlate")
	TObjectPtr<UBoxComponent> PlateTrigger;

	// 발판을 누르려면 캐릭터가 갖고 있어야 하는 상태 태그. 비워 두면 어떤 캐릭터든 누른다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PressurePlate")
	FGameplayTag RequiredStateTag;

	// 올라선 채로 상태가 바뀌는 것을 확인하는 주기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PressurePlate", meta = (ClampMin = "0.05", Units = "s"))
	float RecheckInterval = 0.2f;

private:
	// 올라선 캐릭터가 있는 동안 도는 확인 타이머
	FTimerHandle RecheckTimerHandle;
};
