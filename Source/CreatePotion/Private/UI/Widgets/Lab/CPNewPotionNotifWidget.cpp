// CPNewPotionNotifWidget.cpp

#include "UI/Widgets/Lab/CPNewPotionNotifWidget.h"

#include "Components/TextBlock.h"
#include "UI/Widgets/Common/Container/CPItemSlotWidget.h"

void UCPNewPotionNotifWidget::SetNewPotion(const FCPItemInstance& Potion)
{
	if (NewPotion){
		FContainerItem DisplayItem;
		DisplayItem.Instance = Potion;
		DisplayItem.Stacked = 1;
		DisplayItem.GridIndex = -1;
		NewPotion->UpdateSlot(DisplayItem);
	}

	if (PotionName){
		PotionName->SetText(Potion.GetDisplayName());
	}

	SetAutoClose(AutoCloseDuration);
}

void UCPNewPotionNotifWidget::BindEvents()
{
	Super::BindEvents();
	// UIManager가 SetWidgetToFocus로 포커스를 줄 수 있도록
	SetIsFocusable(true);
}

FReply UCPNewPotionNotifWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 키 입력으로는 닫지 않음 (좌클릭으로만 닫기). 입력은 계속 소비해서 아래 UI/게임으로 새지 않게 함
	return FReply::Handled();
}

FReply UCPNewPotionNotifWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 좌클릭으로만 닫기. 다른 버튼은 무시하되 소비해서 자식 슬롯(NewPotion)이 반응하지 않게 함
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		RequestClose();
	}
	return FReply::Handled();
}
