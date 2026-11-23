// CPFastTravelSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CPFastTravelSubsystem.generated.h"

/**
 * 빠른 이동 처리
 * - 맵에서 선택한 지역 위치로 플레이어 폰을 이동시킨다.
 * - 모든 지역은 처음부터 이동 가능 (해금 없음)
 */
UCLASS()
class CREATEPOTION_API UCPFastTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Location(X/Y 기준)의 지면으로 플레이어 폰 이동. 성공 시 true
	UFUNCTION(BlueprintCallable, Category = "FastTravel")
	bool TravelTo(const FVector& Location, float Yaw, APawn* Pawn);

private:
	// Location 위아래로 라인 트레이스해서 지면 위치를 찾는다. 실패 시 Location 그대로
	FVector FindGroundLocation(const FVector& Location, const APawn* Pawn) const;

private:
	// 지면 탐색 트레이스 범위 (위/아래)
	static constexpr float GroundTraceHalfHeight = 20000.f;

	// 입력한 위치보다 이만큼 위에서부터 1차 탐색
	static constexpr float GroundTraceStartOffset = 500.f;
};
