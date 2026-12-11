// CPFastTravelMapWidget.cpp

#include "UI/Widgets/Field/FastTravel/CPFastTravelMapWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "EngineUtils.h"
#include "Character/CPPlayerController.h"
#include "Field/Actor/CPFastTravelPillar.h"
#include "Field/FastTravel/CPFastTravelSubsystem.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "UI/Widgets/Common/Confirm/CPConfirmPopupWidget.h"
#include "UI/Widgets/Field/FastTravel/CPFastTravelLoadingWidget.h"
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
	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer())){
		PC->BlockPlayerActions();
	}
}

void UCPFastTravelMapWidget::NativeDestruct()
{
	for (UCPFastTravelMarkerWidget* Marker : Markers)
	{
		if (Marker) Marker->OnMarkerClicked.Unbind();
	}
	Markers.Reset();
	
	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer())){
		PC->UnblockPlayerActions();
	}
	
	Super::NativeDestruct();
}

void UCPFastTravelMapWidget::BuildMarkers()
{
	if (!MarkerCanvas) return;

	for (UCPFastTravelMarkerWidget* Marker : Markers)
	{
		if (!Marker) continue;
		Marker->OnMarkerClicked.Unbind();
		Marker->RemoveFromParent();
	}
	Markers.Reset();
	PillarsByArea.Reset();

	UWorld* World = GetWorld();
	if (World && MarkerWidgetClass)
	{
		// 레벨에 배치된 기둥마다 마커 생성 (해금된 지역만)
		for (TActorIterator<ACPFastTravelPillar> It(World); It; ++It)
		{
			ACPFastTravelPillar* Pillar = *It;
			const FName AreaId = Pillar->GetAreaId();
			const FCPFastTravelArea* Area = FindArea(AreaId);
			if (!Area) continue; // 기둥 BeginPlay에서 이미 경고

			if (PillarsByArea.Contains(AreaId))
			{
				UE_LOG(LogTemp, Warning, TEXT("[FastTravel] AreaId(%s) 기둥이 여러 개입니다. %s 무시"),
					*AreaId.ToString(), *Pillar->GetName());
				continue;
			}
			PillarsByArea.Add(AreaId, Pillar);

			if (!IsAreaAvailable(*Area)) continue;

			AddMarker(*Area, Pillar->GetActorLocation());
		}

		// 기둥이 없는 레벨(마을 등): 지역 데이터에 기록된 기둥 위치로 마커 표시
		const UCPFastTravelAreaData* AreaData = UCPFastTravelAreaData::Get();
		if (IsShowingOtherLevel() && AreaData)
		{
			for (const FCPFastTravelArea& Area : AreaData->Areas)
			{
				if (!Area.bHasPillarLocation || Area.Level.IsNull() || !IsAreaAvailable(Area)) continue;

				AddMarker(Area, Area.PillarLocation);
			}
		}
	}
	else if (!MarkerWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravel] MarkerWidgetClass가 비어 있습니다."));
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

void UCPFastTravelMapWidget::AddMarker(const FCPFastTravelArea& Area, const FVector& WorldLocation)
{
	UCPFastTravelMarkerWidget* Marker = CreateWidget<UCPFastTravelMarkerWidget>(this, MarkerWidgetClass);
	if (!Marker) return;

	if (UCanvasPanelSlot* MarkerSlot = MarkerCanvas->AddChildToCanvas(Marker))
	{
		MarkerSlot->SetAutoSize(true);
		MarkerSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		MarkerSlot->SetPosition(WorldToMapUV(WorldLocation) * MapSize);
	}
	Marker->InitMarker(Area.AreaId, Area.DisplayName);
	Marker->OnMarkerClicked.BindUObject(this, &UCPFastTravelMapWidget::HandleMarkerClicked);
	Markers.Add(Marker);
}

void UCPFastTravelMapWidget::UpdatePlayerMarker()
{
	if (!PlayerMarker) return;

	APawn* Pawn = GetOwningPlayerPawn();
	UCanvasPanelSlot* PlayerSlot = Cast<UCanvasPanelSlot>(PlayerMarker->Slot);
	// 다른 레벨에서는 맵 이미지(필드)와 좌표가 맞지 않으므로 숨김
	if (!Pawn || !PlayerSlot || IsShowingOtherLevel())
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
	const FCPFastTravelArea* Area = FindArea(AreaId);
	const ACPFastTravelPillar* Pillar = FindPillar(AreaId);
	if (!Area || !IsAreaAvailable(*Area)) return;
	// 현재 레벨에 기둥이 없으면 다른 레벨로 이동 가능한 지역이어야 함
	if (!Pillar && (!IsShowingOtherLevel() || Area->Level.IsNull())) return;

	UGameInstance* GameInstance = GetGameInstance();
	UCPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UCPUIManagerSubsystem>() : nullptr;
	UCPConfirmPopupWidget* Confirm = (ConfirmWidgetClass && UIManager)
		? Cast<UCPConfirmPopupWidget>(UIManager->PushWidget(ConfirmWidgetClass))
		: nullptr;

	// 확인 위젯 미설정 시 바로 이동
	if (!Confirm)
	{
		TravelToArea(*Area, Pillar);
		return;
	}

	PendingAreaId = AreaId;
	Confirm->SetMessage(FText::FormatNamed(ConfirmMessageFormat, TEXT("AreaName"), Area->DisplayName));
	Confirm->OnConfirmed.AddDynamic(this, &UCPFastTravelMapWidget::HandleTravelConfirmed);
	Confirm->OnCancelled.AddDynamic(this, &UCPFastTravelMapWidget::HandleTravelCancelled);
}

void UCPFastTravelMapWidget::HandleTravelConfirmed()
{
	const FCPFastTravelArea* Area = FindArea(PendingAreaId);
	const ACPFastTravelPillar* Pillar = FindPillar(PendingAreaId);
	PendingAreaId = NAME_None;
	if (Area && (Pillar || IsShowingOtherLevel()))
	{
		TravelToArea(*Area, Pillar);
	}
}

void UCPFastTravelMapWidget::HandleTravelCancelled()
{
	PendingAreaId = NAME_None;
}

void UCPFastTravelMapWidget::TravelToArea(const FCPFastTravelArea& Area, const ACPFastTravelPillar* Pillar)
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance) return;

	// 다른 레벨의 지역: 레벨 로딩 화면으로 이동 (UMG 로딩 위젯은 레벨 전환을 넘기지 못함)
	if (!Pillar)
	{
		UCPFastTravelSubsystem* FastTravel = GameInstance->GetSubsystem<UCPFastTravelSubsystem>();
		RequestClose();
		if (FastTravel)
		{
			FastTravel->TravelToAreaLevel(Area);
		}
		return;
	}

	const FVector Location = Pillar->GetArrivalLocation();
	const float Yaw = Pillar->GetArrivalYaw();

	// 로딩 화면이 있으면 맵을 닫고 로딩 화면 뒤에서 이동
	UCPUIManagerSubsystem* UIManager = GameInstance->GetSubsystem<UCPUIManagerSubsystem>();
	if (LoadingWidgetClass && UIManager)
	{
		RequestClose();
		if (UCPFastTravelLoadingWidget* Loading = Cast<UCPFastTravelLoadingWidget>(UIManager->PushWidget(LoadingWidgetClass)))
		{
			Loading->StartTravel(Location, Yaw);
		}
		return;
	}

	UCPFastTravelSubsystem* FastTravel = GameInstance->GetSubsystem<UCPFastTravelSubsystem>();
	if (!FastTravel) return;

	if (FastTravel->TravelTo(Location, Yaw, GetOwningPlayerPawn()))
	{
		RequestClose();
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravel] %s 지역으로 이동 실패"), *Area.AreaId.ToString());
	}
}

bool UCPFastTravelMapWidget::IsAreaAvailable(const FCPFastTravelArea& Area) const
{
	if (Area.bUnlockedByDefault) return true;

	const UGameInstance* GameInstance = GetGameInstance();
	const UCPFastTravelSubsystem* FastTravel = GameInstance ? GameInstance->GetSubsystem<UCPFastTravelSubsystem>() : nullptr;
	return FastTravel && FastTravel->IsAreaUnlocked(Area.AreaId);
}

const FCPFastTravelArea* UCPFastTravelMapWidget::FindArea(FName AreaId) const
{
	const UCPFastTravelAreaData* AreaData = UCPFastTravelAreaData::Get();
	return AreaData ? AreaData->FindArea(AreaId) : nullptr;
}

ACPFastTravelPillar* UCPFastTravelMapWidget::FindPillar(FName AreaId) const
{
	const TWeakObjectPtr<ACPFastTravelPillar>* Found = PillarsByArea.Find(AreaId);
	return Found ? Found->Get() : nullptr;
}
