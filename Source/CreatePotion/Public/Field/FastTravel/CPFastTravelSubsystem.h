// CPFastTravelSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CPFastTravelSubsystem.generated.h"

struct FCPFastTravelArea;

// 지역이 새로 해금되었음을 알림 (로드·초기화는 제외)
DECLARE_MULTICAST_DELEGATE_TwoParams(FCPFastTravelAreaUnlocked, FName /*AreaId*/, const FText& /*DisplayName*/);

// 세이브 파일에 기록하는 빠른 이동 해금 상태
USTRUCT()
struct FCPFastTravelSaveData
{
	GENERATED_BODY()

	// 해금된 지역 ID
	UPROPERTY()
	TArray<FName> UnlockedAreaIds;
};

/**
 * 빠른 이동 처리
 * - 맵에서 선택한 지역 위치로 플레이어 폰을 이동시킨다.
 * - 필드의 빠른 이동 기둥과 상호작용한 지역만 이동 가능 (저장됨)
 */
UCLASS()
class CREATEPOTION_API UCPFastTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Location(X/Y 기준)의 지면으로 플레이어 폰 이동. 성공 시 true
	UFUNCTION(BlueprintCallable, Category = "FastTravel")
	bool TravelTo(const FVector& Location, float Yaw, APawn* Pawn);

	// 다른 레벨에 있는 지역으로 이동: 그 레벨을 연 뒤 도착한 플레이어를 지역 기둥 앞으로 옮긴다
	bool TravelToAreaLevel(const FCPFastTravelArea& Area);

	// 레벨 이동 후 도착할 지역 ID를 반환하고 비운다 (없으면 None)
	FName ConsumePendingArrivalAreaId();

	// 지역을 해금한다. 새로 열렸을 때만 true를 반환하고 알림
	bool UnlockArea(FName AreaId, const FText& DisplayName);

	// 지역이 해금되었는지 반환
	UFUNCTION(BlueprintPure, Category = "FastTravel")
	bool IsAreaUnlocked(FName AreaId) const;

	// 현재 해금 상태를 세이브용 구조체로 반환
	FCPFastTravelSaveData GetSaveData() const;

	// 세이브에서 읽은 해금 상태로 교체
	void LoadSaveData(const FCPFastTravelSaveData& SaveData);

	// 새 게임을 위해 모든 해금 기록을 비움
	void ResetData();

	// 지역이 새로 해금되었을 때 알림
	FCPFastTravelAreaUnlocked OnAreaUnlocked;

private:
	// Location 위아래로 라인 트레이스해서 지면 위치를 찾는다. 실패 시 Location 그대로
	FVector FindGroundLocation(const FVector& Location, const APawn* Pawn) const;

private:
	// 지면 탐색 트레이스 범위 (위/아래)
	static constexpr float GroundTraceHalfHeight = 20000.f;

	// 입력한 위치보다 이만큼 위에서부터 1차 탐색
	static constexpr float GroundTraceStartOffset = 500.f;

	// 해금된 지역 ID
	UPROPERTY()
	TSet<FName> UnlockedAreaIds;

	// 레벨 이동 후 도착할 지역 ID
	FName PendingArrivalAreaId = NAME_None;
};
