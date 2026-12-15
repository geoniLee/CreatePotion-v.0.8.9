// CPFastTravelMapWidget.h

#pragma once

#include "CoreMinimal.h"
#include "Data/CPFastTravelAreaData.h"
#include "UI/Widgets/Base/CPBasePopupWidget.h"
#include "CPFastTravelMapWidget.generated.h"

class ACPFastTravelPillar;
class UCanvasPanel;
class UImage;
class UWidget;
class UCPFastTravelMarkerWidget;
class UCPConfirmPopupWidget;
class UCPFastTravelLoadingWidget;

/**
 * 빠른 이동 맵 팝업
 * - 맵 이미지는 월드 영역 [WorldMin, WorldMax]를 정사각형으로 표시 (위 = +X(북), 오른쪽 = +Y(동))
 * - 열 때 레벨에 배치된 빠른 이동 기둥을 찾아 기둥마다 마커를 MarkerCanvas에 생성 (이름은 DA_FastTravelAreas)
 * - 해금된 지역의 마커만 표시, 클릭 시 그 기둥의 도착 위치로 이동
 */
UCLASS()
class CREATEPOTION_API UCPFastTravelMapWidget : public UCPBasePopupWidget
{
	GENERATED_BODY()

public:
	// 월드 좌표 -> 맵 정규화 좌표(0~1)
	UFUNCTION(BlueprintPure, Category = "FastTravel")
	FVector2D WorldToMapUV(const FVector& WorldLocation) const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	void BuildMarkers();
	void UpdatePlayerMarker();

	void HandleMarkerClicked(FName AreaId);

	// 확인 팝업 결과
	UFUNCTION()
	void HandleTravelConfirmed();

	UFUNCTION()
	void HandleTravelCancelled();

	// WorldLocation 위치에 지역 마커 추가
	void AddMarker(const FCPFastTravelArea& Area, const FVector& WorldLocation);

	// 로딩 화면(있으면) 뒤에서 실제 이동. Pillar가 없으면(다른 레벨) 지역 레벨을 열어 이동
	void TravelToArea(const FCPFastTravelArea& Area, const ACPFastTravelPillar* Pillar);

	// 현재 레벨에 기둥이 없어 지역 데이터의 기록 위치로 마커를 그렸는지
	bool IsShowingOtherLevel() const { return PillarsByArea.IsEmpty(); }

	const FCPFastTravelArea* FindArea(FName AreaId) const;

	// 이번에 맵을 열 때 찾은 지역 기둥
	ACPFastTravelPillar* FindPillar(FName AreaId) const;

	// 처음부터 열린 지역이거나 기둥으로 해금된 지역인지
	bool IsAreaAvailable(const FCPFastTravelArea& Area) const;

protected:
	// 마커를 올릴 캔버스 (맵 이미지와 같은 크기로 배치)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MarkerCanvas;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> MapImage;

	// 현재 플레이어 위치 표시 (MarkerCanvas의 자식이어야 함)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PlayerMarker;

	// 기둥마다 생성할 마커 위젯
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	TSubclassOf<UCPFastTravelMarkerWidget> MarkerWidgetClass;

	// 마커 클릭 시 이동 확인 팝업 (비어 있으면 확인 없이 이동)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	TSubclassOf<UCPConfirmPopupWidget> ConfirmWidgetClass;

	// {AreaName} = 지역 표시 이름
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	FText ConfirmMessageFormat = NSLOCTEXT("FastTravel", "Confirm", "{AreaName}(으)로 이동하시겠습니까?");

	// 이동 중 로딩 화면 (비어 있으면 로딩 없이 바로 이동)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	TSubclassOf<UCPFastTravelLoadingWidget> LoadingWidgetClass;

	// 맵 이미지가 표현하는 월드 범위 (NewFieldLevel 랜드스케이프 기준)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	FVector2D WorldMin = FVector2D(-50800.f, -50800.f);

	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	FVector2D WorldMax = FVector2D(50800.f, 50800.f);

	// MarkerCanvas 크기 (WBP에서 맵 이미지 크기와 맞춤)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel")
	FVector2D MapSize = FVector2D(900.f, 900.f);

private:
	UPROPERTY()
	TArray<TObjectPtr<UCPFastTravelMarkerWidget>> Markers;

	// 이번에 맵을 열 때 찾은 지역별 기둥
	TMap<FName, TWeakObjectPtr<ACPFastTravelPillar>> PillarsByArea;

	// 확인 대기 중인 지역
	FName PendingAreaId = NAME_None;
};
