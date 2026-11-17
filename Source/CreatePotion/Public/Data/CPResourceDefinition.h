#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Resource/CPResourceType.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPResourceDefinition.generated.h"

class UNiagaraSystem;
class UCPHarvestProfile;

UCLASS()
class CREATEPOTION_API UCPResourceDefinition : public UDataAsset
{
	GENERATED_BODY()
	
public:
	// 채집 방식
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Harvest|Tool")
	ECPResourceHarvestRoute HarvestRoute = ECPResourceHarvestRoute::Existing;
	
	// 요구 도구
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Harvest|Tool")
	ECPHarvestTool RequiredTool = ECPHarvestTool::Axe;
	
	// 채집에 필요한 최소 도구 레벨
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Harvest|Tool", meta=(ClampMin="1"))
	int32 RequiredToolLevel = 1;
	
	// 채집물 체력(필요하다면)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Harvest|Tool", meta=(ClampMin="1"))
	float ResourceMaxHealth = 100.f;
	
	// 채집물 메시
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TSoftObjectPtr<UStaticMesh> Mesh;
	
	// 특수 채집물 이펙트
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Special")
	TObjectPtr<UNiagaraSystem> SpecialIdleFX;
	
	// 캐릭터 통과 막을지
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	bool bBlockPawn = false;
	
	// 도구로 칠 때 타격 지점에 생성할 이펙트(나무 조각, 돌가루 등)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Tool")
	TObjectPtr<UNiagaraSystem> ToolHitFX;

	// 도구로 칠 때 재생할 소리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Tool")
	TObjectPtr<USoundBase> ToolHitSound;

	// 체력이 0이 되어 채집될 때 이펙트(비우면 ToolHitFX 사용)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Tool")
	TObjectPtr<UNiagaraSystem> ToolBreakFX;

	// 체력이 0이 되어 채집될 때 소리(비우면 ToolHitSound 사용)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Tool")
	TObjectPtr<USoundBase> ToolBreakSound;
	
	// 특수 채집물 채집 방식
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Harvest|Special")
	TArray<TObjectPtr<UCPHarvestProfile>> SpecialHarvestProfiles;
	
	// 채집 데이터
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Harvest")
	FCPHarvestData HarvestData;
	
	// 리스폰 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Respawn",
		meta = (ClampMin = "10"))
	float RespawnDuration = 60.f;
};
