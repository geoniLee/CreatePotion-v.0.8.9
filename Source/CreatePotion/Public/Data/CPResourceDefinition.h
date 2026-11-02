#pragma once

#include "CoreMinimal.h"
//#include "NiagaraSystem.h"
#include "Engine/DataAsset.h"
#include "Resource/CPResourceType.h"
#include "CPResourceDefinition.generated.h"

class UNiagaraSystem;
class UCPHarvestProfile;

UCLASS()
class CREATEPOTION_API UCPResourceDefinition : public UDataAsset
{
	GENERATED_BODY()
	
public:
	// 채집물 메시
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TSoftObjectPtr<UStaticMesh> Mesh;
	
	// 특수 채집물 이펙트
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Presentation|Special")
	TObjectPtr<UNiagaraSystem> SpecialIdleFX;
	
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
