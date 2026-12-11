// CPFastTravelMapComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CPFastTravelMapComponent.generated.h"

class UInputAction;
class UCPFastTravelMapWidget;

/**
 * 플레이어에 부착: 단축키로 빠른 이동 맵 열기/닫기
 * - AllowedLevelNames에 포함된 레벨에서만 동작
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CREATEPOTION_API UCPFastTravelMapComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCPFastTravelMapComponent();

	UFUNCTION(BlueprintCallable, Category = "FastTravel")
	void ToggleMap();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// CPInventoryComponent와 동일: PlayerController 입력 컴포넌트가 준비될 때까지 재시도
	void TryBindInput();

	bool IsMapAllowedInCurrentLevel() const;

	// 다른 레벨에서 빠른 이동해 왔으면 그 지역 기둥 앞으로 옮긴다
	void HandlePendingArrival();

protected:
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ToggleMapAction;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UCPFastTravelMapWidget> MapWidgetClass;

	// 맵을 열 수 있는 레벨 이름 (비어 있으면 모든 레벨 허용)
	UPROPERTY(EditAnywhere, Category = "FastTravel")
	TArray<FName> AllowedLevelNames;

private:
	FTimerHandle InputBindingTimerHandle;

	int32 BindRetryCount = 0;
};
