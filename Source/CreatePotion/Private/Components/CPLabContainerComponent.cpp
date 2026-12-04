// CPLabContainerComponent.h

#include "Components/CPLabContainerComponent.h"
#include "Types/CPContainerTypes.h"

UCPLabContainerComponent::UCPLabContainerComponent()
{
	ContainerType = EContainerType::Slot1D;
	MaxSlots = 3;
	MaxStack = 1;

	// 아이템 최대 사이즈에 맞게 
	Columns = 3;
	Rows = 3;

	TargetContext = EUITargetContext::Lab;
}

bool UCPLabContainerComponent::CanAcceptInstance(const FCPItemInstance& InInstance, int32 IgnoreGridIndex) const
{
	// 포션은 재료로 투입 불가
	if (bRejectPotions && InInstance.IsPotion())
	{
		return false;
	}

	// 한 번만 얻는 아이템은 가공에 소모되지 않도록 넣지 않는다.
	if (InInstance.SourceItemData && InInstance.SourceItemData->bOneTimeItem)
	{
		return false;
	}

	if (!bUniqueIngredients || !InInstance.SourceItemData)
	{
		return true;
	}
	
	// 같은 재료가 이미 다른 칸에 있으면 거부
	for (const FContainerItem& Item : ContainerItems)
	{
		if (Item.GridIndex != IgnoreGridIndex && Item.Instance.SourceItemData == InInstance.SourceItemData)
		{
			return false;
		}
	}
	return true;
}

TArray<UCPForageableItemData*> UCPLabContainerComponent::GetIngredientsData() const
{
	TArray<UCPForageableItemData*> SelectedIngredients;

	for (const FContainerItem& Item : ContainerItems)
	{
		if (Item.Instance.SourceItemData)
		{
			SelectedIngredients.Add(Item.Instance.SourceItemData);
		}
	}

	return SelectedIngredients;
}
