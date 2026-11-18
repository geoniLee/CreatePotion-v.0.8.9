// CPGridSlotWidgetBase.cpp

#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"

#include "Character/CPPlayerController.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"

FReply UCPGridSlotWidgetBase::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!OwnerContainer){
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	ClickedGridIndex = GetClickedSlotGridIndex(InGeometry, InMouseEvent);

	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (!PC){
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	bool bHandled = false;

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton){
		if (InMouseEvent.IsLeftControlDown()){
			bHandled = HandleCtrlLeftClick();
		}else if (InMouseEvent.IsShiftDown()){
			bHandled = HandleShiftLeftClick();
		}else if (InMouseEvent.IsAltDown()){
			bHandled = HandleAltLeftClick();
		}else{
			HandleLeftClickOnly();
			bHandled = true;
		}
	}
	
	return bHandled ? FReply::Handled() : Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UCPGridSlotWidgetBase::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry,
	const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton){
		return NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}
	
	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

UCPContainerMainWidget* UCPGridSlotWidgetBase::GetContainerWidget() const
{
	return GetTypedOuter<UCPContainerMainWidget>();
}

bool UCPGridSlotWidgetBase::HandleLeftClickOnly()
{
	UCPContainerMainWidget* Widget = GetContainerWidget();
	return Widget && Widget->HandleLeftClickOnly(this);
}

bool UCPGridSlotWidgetBase::HandleCtrlLeftClick()
{
	UCPContainerMainWidget* Widget = GetContainerWidget();
	return Widget && Widget->HandleCtrlLeftClick(this);
}

bool UCPGridSlotWidgetBase::HandleShiftLeftClick()
{
	UCPContainerMainWidget* Widget = GetContainerWidget();
	return Widget && Widget->HandleShiftLeftClick(this);
}

bool UCPGridSlotWidgetBase::HandleAltLeftClick()
{
	UCPContainerMainWidget* Widget = GetContainerWidget();
	return Widget && Widget->HandleAltLeftClick(this);
}
