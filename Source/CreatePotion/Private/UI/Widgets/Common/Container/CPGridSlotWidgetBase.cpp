// CPGridSlotWidgetBase.cpp

#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"

#include "Character/CPPlayerController.h"
#include "UI/Context/CPContainerContextBase.h"

FReply UCPGridSlotWidgetBase::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 소속 컨테이너가 없는 슬롯(초기화 안 됨)은 처리 불가
	if (!OwnerContainer){
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	ClickedGridIndex = GetClickedSlotGridIndex(InGeometry, InMouseEvent);

	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (!PC || !PC->CurrentContextHandler){
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	UCPContainerContextBase* ContextHandler = PC->CurrentContextHandler;
	bool bHandled = false;

	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton){
		if (InMouseEvent.IsLeftControlDown()){
			bHandled = ContextHandler->HandleCtrlLeftClick(this);
		}else if (InMouseEvent.IsShiftDown()){
			bHandled = ContextHandler->HandleShiftLeftClick(this);
		}else if (InMouseEvent.IsAltDown()){
			bHandled = ContextHandler->HandleAltLeftClick(this);
		}else{
			ContextHandler->HandleLeftClickOnly(this);
			bHandled = true;
		}
	}
	else if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton){
		if (InMouseEvent.IsLeftControlDown())      bHandled = ContextHandler->HandleCtrlRightClick(this);
		else if (InMouseEvent.IsShiftDown())       bHandled = ContextHandler->HandleShiftRightClick(this);
		else if (InMouseEvent.IsAltDown())         bHandled = ContextHandler->HandleAltRightClick(this);
		else                                       bHandled = ContextHandler->HandleRightClickOnly(this);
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
