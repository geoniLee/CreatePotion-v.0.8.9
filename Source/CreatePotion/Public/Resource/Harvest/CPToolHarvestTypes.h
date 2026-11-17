#pragma once

#include "CoreMinimal.h"
#include "CPToolHarvestTypes.generated.h"

// 채집 방식
UENUM(BlueprintType)
enum class ECPResourceHarvestRoute : uint8 { Existing, Tool };

// 필요 도구
UENUM(BlueprintType)
enum class ECPHarvestTool : uint8 { None, Axe, Pickaxe, Hoe };