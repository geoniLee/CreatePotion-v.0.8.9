// CPFastTravelMapWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBasePopupWidget.h"
#include "CPFastTravelMapWidget.generated.h"

class UCanvasPanel;
class UImage;
class UWidget;
class UCPFastTravelMarkerWidget;
class UCPConfirmPopupWidget;
class UCPFastTravelLoadingWidget;

/**
 * 맵에서 선택 가능한 빠른 이동 지역
 */
USTRUCT(BlueprintType)
struct FCPFastTravelArea
{
	GENERATED_BODY()

	// 맵 내에서 고유한 ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	FName AreaId;

	// 맵에 표시될 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	FText DisplayName;

	// 도착 위치 (월드). 마커 위치도 여기서 계산. Z는 대략이어도 지면을 찾아 보정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	FVector ArrivalLocation = FVector::ZeroVector;

	// 도착 후 바라볼 방향
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	float ArrivalYaw = 0.f;
};

/**
 * 빠른 이동 맵 팝업
 * - 맵 이미지는 월드 영역 [WorldMin, WorldMax]를 정사각형으로 표시 (위 = +X(북), 오른쪽 = +Y(동))
 * - Areas 목록의 지역마다 마커를 생성, 클릭 시 해당 지역으로 이동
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

	// 로딩 화면(있으면) 뒤에서 실제 이동
	void TravelToArea(const FCPFastTravelArea& Area);

	const FCPFastTravelArea* FindArea(FName AreaId) const;

protected:
	// 마커를 올릴 캔버스 (맵 이미지와 같은 크기로 배치)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MarkerCanvas;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> MapImage;

	// 현재 플레이어 위치 표시 (MarkerCanvas의 자식이어야 함)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> PlayerMarker;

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

	// 이동 가능한 지역 목록
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FastTravel")
	TArray<FCPFastTravelArea> Areas;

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

	// 확인 대기 중인 지역
	FName PendingAreaId = NAME_None;
};
