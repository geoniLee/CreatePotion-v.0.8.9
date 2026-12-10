// CPFastTravelMarkerWidget.cpp

#include "UI/Widgets/Field/FastTravel/CPFastTravelMarkerWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

void UCPFastTravelMarkerWidget::InitMarker(FName InAreaId, const FText& InDisplayName)
{
	AreaId = InAreaId;

	if (NameText)
	{
		NameText->SetText(InDisplayName);
	}
}

void UCPFastTravelMarkerWidget::BindEvents()
{
	Super::BindEvents();
	if (MarkerButton)
	{
		MarkerButton->OnClicked.AddUniqueDynamic(this, &UCPFastTravelMarkerWidget::HandleButtonClicked);
	}
}

void UCPFastTravelMarkerWidget::UnbindEvents()
{
	if (MarkerButton)
	{
		MarkerButton->OnClicked.RemoveDynamic(this, &UCPFastTravelMarkerWidget::HandleButtonClicked);
	}
	Super::UnbindEvents();
}

void UCPFastTravelMarkerWidget::HandleButtonClicked()
{
	OnMarkerClicked.ExecuteIfBound(AreaId);
}
