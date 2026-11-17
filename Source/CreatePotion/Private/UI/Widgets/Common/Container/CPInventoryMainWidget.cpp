// CPInventoryMainWidget.cpp

#include "UI/Widgets/Common/Container/CPInventoryMainWidget.h"
#include "Character/CPPlayerController.h"
#include "Components/CPInventoryComponent.h"
#include "UI/Widgets/Common/Container/CPToolSlotBarWidget.h"

void UCPInventoryMainWidget::HandleCloseRequested()
{
	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer()))
	{
		if (PC->CachedInventoryComponent)
		{
			PC->CachedInventoryComponent->CloseInventoryUI();
		}
	}
}

void UCPInventoryMainWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	OnNativeVisibilityChanged.AddUObject(this, &UCPInventoryMainWidget::HandleVisibilityChanged);
}

void UCPInventoryMainWidget::HandleVisibilityChanged(ESlateVisibility InVisibility)
{
	if (!ToolSlotBar)
	{
		return;
	}

	if (InVisibility == ESlateVisibility::Collapsed || InVisibility == ESlateVisibility::Hidden)
	{
		ToolSlotBar->HideDetail();
	}
	else
	{
		ToolSlotBar->RefreshSlots();
	}
}

bool UCPInventoryMainWidget::HandleEscape()
{
	HandleCloseRequested();
	return true;
}
