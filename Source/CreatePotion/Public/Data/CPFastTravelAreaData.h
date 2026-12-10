// CPFastTravelAreaData.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CPFastTravelAreaData.generated.h"

/**
 * 빠른 이동 지역 하나
 */
USTRUCT(BlueprintType)
struct FCPFastTravelArea
{
	GENERATED_BODY()

	// 지역 고유 ID. 기둥·맵 마커가 이 값으로 지역을 고르고, 세이브에도 이 값이 남는다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	FName AreaId;

	// 맵 마커, 상호작용, 해금 알림에 표시될 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	FText DisplayName;

	// 켜면 기둥을 쓰지 않아도 처음부터 이동 가능 (시작 지역용. 맵 표시·도착 위치는 여전히 그 지역 기둥 기준)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	bool bUnlockedByDefault = false;
};

/**
 * 빠른 이동 지역 목록. 지역 정보는 여기서만 편집한다
 * - CPDTSettings의 FastTravelAreaData로 지정
 * - 맵 위젯, 기둥, 맵 마커가 모두 이 데이터를 읽는다
 */
UCLASS()
class CREATEPOTION_API UCPFastTravelAreaData : public UDataAsset
{
	GENERATED_BODY()

public:
	// CPDTSettings에 지정된 지역 데이터 (지정되지 않았으면 nullptr)
	static const UCPFastTravelAreaData* Get();

	// 기둥·마커의 AreaId 드롭다운 목록
	static TArray<FString> GetAreaIdOptions();

	const FCPFastTravelArea* FindArea(FName AreaId) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel", meta = (TitleProperty = "AreaId"))
	TArray<FCPFastTravelArea> Areas;
};
