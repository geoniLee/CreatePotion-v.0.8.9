#include "UI/Widgets/Common/Container/CPToolSlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UCPToolSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 커서 진입·이탈을 받으려면 칸 자체가 히트 테스트 대상이어야 한다
	SetVisibility(ESlateVisibility::Visible);

	// 구성 전에 받은 정보가 있으면 그대로, 없으면 빈 칸으로 그린다
	SetToolInfo(Info);
}

void UCPToolSlotWidget::SetToolInfo(const FCPToolSlotInfo& InInfo)
{
	Info = InInfo;

	const bool bHasTool = Info.Tool != ECPHarvestTool::None;
	const bool bUnlocked = bHasTool && Info.Level > 0;

	if (ToolIcon)
	{
		if (bHasTool && Info.Icon)
		{
			ToolIcon->SetBrushFromTexture(Info.Icon, false);
			ToolIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			ToolIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (LevelText)
	{
		if (bUnlocked)
		{
			LevelText->SetText(FText::Format(LevelFormat, FText::AsNumber(Info.Level)));
			LevelText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			LevelText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (LockedOverlay)
	{
		LockedOverlay->SetVisibility(bHasTool && !bUnlocked
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	
	if (EquippedBorder)
	{
		EquippedBorder->SetVisibility(Info.bEquipped
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	const bool bShowKeyIcon = KeyIcon && bHasTool && Info.EquipKeyIcon;

	if (KeyIcon)
	{
		if (bShowKeyIcon)
		{
			KeyIcon->SetBrushFromTexture(Info.EquipKeyIcon, false);
			KeyIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			// 글자 칸이 있으면 그쪽이 자리를 잡는다. 없으면 높이가 달라지지 않게 자리만 남긴다
			KeyIcon->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void UCPToolSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	OnHoverChanged.ExecuteIfBound(Info, true);
}

void UCPToolSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	OnHoverChanged.ExecuteIfBound(Info, false);
}

FReply UCPToolSlotWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
	&& OnClicked.IsBound() && OnClicked.Execute(Info))
	{
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UCPToolSlotWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 빠르게 두 번 누르면 두 번째 클릭이 더블클릭 이벤트로 온다. 일반 클릭과 같이 처리한다
	return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
