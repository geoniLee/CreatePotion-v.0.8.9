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
