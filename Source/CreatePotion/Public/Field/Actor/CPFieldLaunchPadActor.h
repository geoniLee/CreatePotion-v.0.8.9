#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPFieldToggleActor.h"
#include "CPFieldLaunchPadActor.generated.h"

class ACharacter;
class UBoxComponent;

// 켜진 동안 위에 올라선 캐릭터를 위로 쏘아 올리는 발판. 탄성 버섯과 증기 분출구에 쓴다.
UCLASS()
class CREATEPOTION_API ACPFieldLaunchPadActor : public ACPFieldToggleActor
{
	GENERATED_BODY()

public:
	ACPFieldLaunchPadActor();

protected:
	virtual void BeginPlay() override;

	// 켜지는 순간 이미 올라서 있던 캐릭터도 쏘아 올린다.
	virtual void HandleFieldActiveChanged(bool bNowActive) override;

	// 캐릭터를 쏘아 올린 직후 부른다. 튕기는 소리와 이펙트를 Blueprint에서 붙인다.
	UFUNCTION(BlueprintImplementableEvent, Category = "LaunchPad")
	void OnCharacterLaunched(ACharacter* Character);

private:
	// 판정 영역에 캐릭터가 들어왔을 때 켜져 있으면 쏘아 올린다.
	UFUNCTION()
	void HandleLaunchTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// LaunchHeight까지 오르는 속도를 계산해 캐릭터를 위로 쏜다.
	void LaunchCharacterUp(ACharacter* Character);

protected:
	// 발판 윗면에 두는 판정 영역
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LaunchPad")
	TObjectPtr<UBoxComponent> LaunchTrigger;

	// 쏘아 올렸을 때 발판 윗면에서 오르는 높이
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LaunchPad", meta = (ClampMin = "0.0", Units = "cm"))
	float LaunchHeight = 600.f;
};
