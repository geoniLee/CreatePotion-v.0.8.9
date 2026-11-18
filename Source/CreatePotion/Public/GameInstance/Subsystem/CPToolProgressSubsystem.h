#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPToolProgressSubsystem.generated.h"

// 도구 레벨이 바뀌었음을 알림(0은 미해금)
DECLARE_MULTICAST_DELEGATE_TwoParams(FCPToolLevelChanged, ECPHarvestTool, int32);

// 미해금이던 도구를 처음 쓸 수 있게 되었음을 알림
DECLARE_MULTICAST_DELEGATE_OneParam(FCPToolUnlocked, ECPHarvestTool);

// 세이브 파일에 기록하는 도구별 레벨
USTRUCT()
struct FCPToolProgressSaveData
{
	GENERATED_BODY()

	// 도구 종류별 레벨
	UPROPERTY()
	TMap<ECPHarvestTool, int32> ToolLevels;
};

// 도구별 해금·레벨 상태를 맵 이동과 저장에 걸쳐 보관
UCLASS()
class CREATEPOTION_API UCPToolProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// 현재 도구 레벨을 세이브용 구조체로 반환
	FCPToolProgressSaveData GetSaveData() const;

	// 세이브에서 읽은 도구 레벨로 교체
	void LoadSaveData(const FCPToolProgressSaveData& SaveData);

	// 새 게임을 위해 모든 기록을 비움
	void ResetData();

	// 도구의 현재 레벨
	UFUNCTION(BlueprintPure, Category="Tool|Progress")
	int32 GetToolLevel(ECPHarvestTool Tool) const;

	// 도구 레벨을 지정 값으로 바꿈(해금·레벨업·테스트 지급의 공통 진입점)
	UFUNCTION(BlueprintCallable, Category="Tool|Progress")
	void SetToolLevel(ECPHarvestTool Tool, int32 NewLevel);

	// 기록이 없는 도구에만 시작 레벨을 넣음(새 게임·이전 세이브)
	void RegisterStartLevel(ECPHarvestTool Tool, int32 StartLevel);

	// 레벨이 실제로 바뀌었을 때 알림
	FCPToolLevelChanged OnToolLevelChanged;
	
	// 레벨이 0에서 1 이상으로 올랐을 때만 알림(시작 레벨 등록과 로드는 제외)
	FCPToolUnlocked OnToolUnlocked;

private:
	// 도구 종류별 레벨
	UPROPERTY()
	TMap<ECPHarvestTool, int32> ToolLevels;
};