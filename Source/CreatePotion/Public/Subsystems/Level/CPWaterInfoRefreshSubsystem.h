// CPWaterInfoRefreshSubsystem.h

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CPWaterInfoRefreshSubsystem.generated.h"

class UTexture2D;

// 물이 있는 게임 월드가 시작될 때 지형 하이트맵을 최고 해상도로 올려 두고 WaterInfo를 다시 그리게 하는 월드 서브시스템
UCLASS()
class CREATEPOTION_API UCPWaterInfoRefreshSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	// 월드의 지형 컴포넌트들이 쓰는 하이트맵을 중복 없이 모은다
	static void CollectHeightmaps(UWorld& InWorld, TSet<UTexture2D*>& OutHeightmaps);

	// 월드의 모든 Water 존에 WaterInfo 텍스처 다시 그리기를 표시한다
	void RequestWaterInfoRebuild(UWorld& InWorld) const;
};
