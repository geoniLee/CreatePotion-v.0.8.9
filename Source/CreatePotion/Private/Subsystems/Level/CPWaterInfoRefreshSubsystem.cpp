// CPWaterInfoRefreshSubsystem.cpp

#include "Subsystems/Level/CPWaterInfoRefreshSubsystem.h"

#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"
#include "LandscapeComponent.h"
#include "LandscapeProxy.h"
#include "WaterZoneActor.h"

DEFINE_LOG_CATEGORY_STATIC(LogCPWaterInfoRefresh, Log, All);

bool UCPWaterInfoRefreshSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld();
}

void UCPWaterInfoRefreshSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	TActorIterator<AWaterZone> ZoneIt(&InWorld);
	if (!ZoneIt)
	{
		return;
	}

	TSet<UTexture2D*> Heightmaps;
	CollectHeightmaps(InWorld, Heightmaps);

	const double StartSeconds = FPlatformTime::Seconds();

	// 모든 밉을 상주 대상으로 표시한 뒤, 각 텍스처의 스트리밍이 끝날 때까지 기다린다
	for (UTexture2D* Heightmap : Heightmaps)
	{
		Heightmap->bForceMiplevelsToBeResident = true;
	}
	for (UTexture2D* Heightmap : Heightmaps)
	{
		Heightmap->WaitForStreaming();
	}

	int32 FullyStreamedCount = 0;
	for (UTexture2D* Heightmap : Heightmaps)
	{
		if (Heightmap->IsFullyStreamedIn())
		{
			++FullyStreamedCount;
		}
	}

	const double ElapsedMs = (FPlatformTime::Seconds() - StartSeconds) * 1000.0;
	if (FullyStreamedCount == Heightmaps.Num())
	{
		UE_LOG(LogCPWaterInfoRefresh, Log, TEXT("%s: 하이트맵 %d개를 최고 해상도로 올림 (%.1f ms)"),
			*InWorld.GetMapName(), Heightmaps.Num(), ElapsedMs);
	}
	else
	{
		UE_LOG(LogCPWaterInfoRefresh, Warning, TEXT("%s: 하이트맵 %d/%d개만 최고 해상도 (%.1f ms). 물 높이 정보가 낮은 해상도 지형으로 그려질 수 있음"),
			*InWorld.GetMapName(), FullyStreamedCount, Heightmaps.Num(), ElapsedMs);
	}

	RequestWaterInfoRebuild(InWorld);
}

void UCPWaterInfoRefreshSubsystem::CollectHeightmaps(UWorld& InWorld, TSet<UTexture2D*>& OutHeightmaps)
{
	for (TActorIterator<ALandscapeProxy> It(&InWorld); It; ++It)
	{
		for (const ULandscapeComponent* Component : It->LandscapeComponents)
		{
			if (!Component)
			{
				continue;
			}

			if (UTexture2D* Heightmap = Component->GetHeightmap())
			{
				OutHeightmaps.Add(Heightmap);
			}
		}
	}
}

void UCPWaterInfoRefreshSubsystem::RequestWaterInfoRebuild(UWorld& InWorld) const
{
	for (TActorIterator<AWaterZone> It(&InWorld); It; ++It)
	{
		It->MarkForRebuild(EWaterZoneRebuildFlags::UpdateWaterInfoTexture, this);
	}
}
