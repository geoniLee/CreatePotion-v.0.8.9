#pragma once

#include "CoreMinimal.h"
#include "CPToolHarvestTypes.generated.h"

// 채집 방식
UENUM(BlueprintType)
enum class ECPResourceHarvestRoute : uint8 { Existing, Tool };

// 필요 도구
UENUM(BlueprintType)
enum class ECPHarvestTool : uint8 { None, Axe, Pickaxe, Hoe };

// 도구 칸과 상세 팝업이 표시하는 도구 하나의 현재 정보
USTRUCT(BlueprintType)
struct FCPToolSlotInfo
{
	GENERATED_BODY()

	// 도구 종류(None이면 표시할 도구가 없는 빈 칸)
	UPROPERTY(BlueprintReadOnly)
	ECPHarvestTool Tool = ECPHarvestTool::None;

	// 현재 레벨(0은 미해금)
	UPROPERTY(BlueprintReadOnly)
	int32 Level = 0;

	// 설정된 최대 레벨
	UPROPERTY(BlueprintReadOnly)
	int32 MaxLevel = 0;

	// 표시 레벨의 타격당 데미지(미해금이면 1레벨 값)
	UPROPERTY(BlueprintReadOnly)
	float Damage = 0.f;

	// 표시 레벨의 아이콘(미해금이면 1레벨 아이콘)
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTexture2D> Icon;

	// 표시 레벨의 이름
	UPROPERTY(BlueprintReadOnly)
	FText DisplayName;

	// 표시 레벨의 설명
	UPROPERTY(BlueprintReadOnly)
	FText Description;
	
	// Tools 배열에서의 위치(빈 칸이면 INDEX_NONE)
	UPROPERTY(BlueprintReadOnly)
	int32 ToolIndex = INDEX_NONE;

	// 지금 손에 장착 중인지
	UPROPERTY(BlueprintReadOnly)
	bool bEquipped = false;

	// 장착 키의 표시 이름(키가 지정되지 않았으면 빈 글자)
	UPROPERTY(BlueprintReadOnly)
	FText EquipKeyText;
	
	// 장착 키 그림(지정되지 않았으면 nullptr)
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTexture2D> EquipKeyIcon;
};