// CPFastTravelMapWidget.cpp

#include "UI/Widgets/Field/FastTravel/CPFastTravelMapWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Field/FastTravel/CPFastTravelSubsystem.h"
#include "UI/Widgets/Field/FastTravel/CPFastTravelMarkerWidget.h"

FVector2D UCPFastTravelMapWidget::WorldToMapUV(const FVector& WorldLocation) const
{
	const FVector2D Range = WorldMax - WorldMin;
	if (FMath::IsNearlyZero(Range.X) || FMath::IsNearlyZero(Range.Y)) return FVector2D(0.5f, 0.5f);

	// 화면 U(가로) = 월드 Y(동쪽), 화면 V(세로) = 월드 -X(북쪽이 위)
	const float U = (WorldLocation.Y - WorldMin.Y) / Range.Y;
	const float V = (WorldMax.X - WorldLocation.X) / Range.X;
	return FVector2D(FMath::Clamp(U, 0.f, 1.f), FMath::Clamp(V, 0.f, 1.f));
}

void UCPFastTravelMapWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BuildMarkers();
	UpdatePlayerMarker();
}

void UCPFastTravelMapWidget::NativeDestruct()
{
	for (UCPFastTravelMarkerWidget* Marker : Markers)
	{
		if (Marker) Marker->OnMarkerClicked.Unbind();
	}
	Markers.Reset();
	Super::NativeDestruct();
}

void UCPFastTravelMapWidget::BuildMarkers()
{
	if (!MarkerCanvas || !MarkerWidgetClass) return;

	// 재생성 시 기존 마커 제거
	for (UCPFastTravelMarkerWidget* Marker : Markers)
	{
		if (Marker) Marker->RemoveFromParent();
	}
	Markers.Reset();

	for (const FCPFastTravelArea& Area : Areas)
	{
		UCPFastTravelMarkerWidget* Marker = CreateWidget<UCPFastTravelMarkerWidget>(this, MarkerWidgetClass);
		if (!Marker) continue;

		Marker->InitMarker(Area.AreaId, Area.DisplayName);
		Marker->OnMarkerClicked.BindUObject(this, &UCPFastTravelMapWidget::HandleMarkerClicked);

		if (UCanvasPanelSlot* CanvasSlot = MarkerCanvas->AddChildToCanvas(Marker))
		{
			const FVector2D UV = WorldToMapUV(Area.ArrivalLocation);
			CanvasSlot->SetAutoSize(true);
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CanvasSlot->SetPosition(UV * MapSize);
		}
		Markers.Add(Marker);
	}

	// 플레이어 마커가 지점 마커 위에 그려지도록 맨 뒤로 이동
	if (PlayerMarker && PlayerMarker->GetParent() == MarkerCanvas)
	{
		MarkerCanvas->RemoveChild(PlayerMarker);
		if (UCanvasPanelSlot* PlayerSlot = MarkerCanvas->AddChildToCanvas(PlayerMarker))
		{
			PlayerSlot->SetAutoSize(true);
			PlayerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		}
	}
}

void UCPFastTravelMapWidget::UpdatePlayerMarker()
{
	if (!PlayerMarker) return;

	APawn* Pawn = GetOwningPlayerPawn();
	UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(PlayerMarker->Slot);
	if (!Pawn || !PlayerSlot)
	{
		PlayerMarker->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	PlayerMarker->SetVisibility(ESlateVisibility::HitTestInvisible);
	PlayerSlot->SetPosition(WorldToMapUV(Pawn->GetActorLocation()) * MapSize);

	// 플레이어가 바라보는 방향으로 회전 (위 = +X 기준)
	PlayerMarker->SetRenderTransformAngle(Pawn->GetActorRotation().Yaw);
}

void UCPFastTravelMapWidget::HandleMarkerClicked(FName AreaId)
{
	const FCPFastTravelArea* Area = Areas.FindByPredicate([AreaId](const FCPFastTravelArea& Entry)
	{
		return Entry.AreaId == AreaId;
	});
	if (!Area) return;

	UGameInstance* GameInstance = GetGameInstance();
	UCPFastTravelSubsystem* FastTravel = GameInstance ? GameInstance->GetSubsystem<UCPFastTravelSubsystem>() : nullptr;
	if (!FastTravel) return;

	if (FastTravel->TravelTo(Area->ArrivalLocation, Area->ArrivalYaw, GetOwningPlayerPawn()))
	{
		RequestClose();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravel] %s 지역으로 이동 실패"), *AreaId.ToString());
	}
}
