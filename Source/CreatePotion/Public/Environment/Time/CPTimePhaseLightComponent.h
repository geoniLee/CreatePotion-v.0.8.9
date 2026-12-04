#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "CPTimePhaseLightComponent.generated.h"

class UPrimitiveComponent;

// 시간 단계에 맞춰 소유 액터의 가짜 라이트 밝기를 켜고 끄는 컴포넌트 (랜턴 BP 등에 추가)
UCLASS(ClassGroup = (CreatePotion), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPTimePhaseLightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCPTimePhaseLightComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleTimePhaseChanged(ECPTimePhase Phase);

	// 라이트를 찾고 시간 단계 변경에 연결
	void InitializeLights();

	// 소유 액터에서 대상 컴포넌트와 원래 밝기 저장
	void CacheLights();

private:
	// 가짜 라이트 컴포넌트 이름
	UPROPERTY(EditAnywhere, Category = "Time Phase Light")
	FName LightComponentName = TEXT("FLight");

	// 밝기(Powar)가 들어있는 Custom Primitive Data 인덱스
	UPROPERTY(EditAnywhere, Category = "Time Phase Light", meta = (ClampMin = "0"))
	int32 PowerDataIndex = 5;

	// 라이트를 켜는 시간 단계 (태양 궤도 기준 하늘이 밤인 구간 = GetCurrentPhase의 Night·Dawn)
	UPROPERTY(EditAnywhere, Category = "Time Phase Light")
	TArray<ECPTimePhase> OnPhases;

	UPROPERTY(Transient)
	TObjectPtr<UCPTimeSubsystem> TimeSubsystem;

	// 대상 컴포넌트와 원래 밝기
	TArray<TPair<TWeakObjectPtr<UPrimitiveComponent>, float>> Lights;
};
