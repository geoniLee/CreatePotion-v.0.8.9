#include "UI/Widgets/Common/Container/CPToolDetailPopupWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Blueprint/WidgetLayoutLibrary.h"

#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "UI/Widgets/Base/CPWidgetLocationPlacer.h"

void UCPToolDetailPopupWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UCPToolDetailPopupWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (GetVisibility() != ESlateVisibility::Collapsed)
	{
		UpdatePositionToMouse();
	}
}

void UCPToolDetailPopupWidget::ShowDetail(const FCPToolSlotInfo& Info)
{
	if (Info.Tool == ECPHarvestTool::None)
	{
		return;
	}

	const bool bUnlocked = Info.Level > 0;

	if (NameText)
	{
		NameText->SetText(Info.DisplayName);
	}

	if (ToolIcon)
	{
		if (Info.Icon)
		{
			ToolIcon->SetBrushFromTexture(Info.Icon, false);
			ToolIcon->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			ToolIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (LevelText)
	{
		LevelText->SetText(bUnlocked
			? FText::Format(LevelFormat, FText::AsNumber(Info.Level), FText::AsNumber(Info.MaxLevel))
			: LockedText);
	}

	if (DamageText)
	{
		if (bUnlocked)
		{
			DamageText->SetText(FText::Format(DamageFormat, FText::AsNumber(Info.Damage)));
			DamageText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			DamageText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (DescriptionText)
	{
		if (Info.Description.IsEmpty())
		{
			DescriptionText->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			DescriptionText->SetText(Info.Description);
			DescriptionText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	SetAlignmentInViewport(FVector2D(0.f, 0.f));
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	UpdatePositionToMouse();
}

void UCPToolDetailPopupWidget::UpdatePositionToMouse()
{
	const FVector2D MousePos = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	const FVector2D Pos = CPWidgetLocationPlacer::CalcPositionNearCursor(this, MousePos, FVector2D(20.f, 20.f));
	SetPositionInViewport(Pos, false);
}

void UCPToolDetailPopupWidget::HideDetail()
{
	SetVisibility(ESlateVisibility::Collapsed);
}