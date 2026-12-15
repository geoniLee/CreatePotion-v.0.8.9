// CPFastTravelAreaData.cpp

#include "Data/CPFastTravelAreaData.h"

#include "Settings/CPDTSettings.h"

const UCPFastTravelAreaData* UCPFastTravelAreaData::Get()
{
	const UCPDTSettings* Settings = GetDefault<UCPDTSettings>();
	return Settings ? Settings->FastTravelAreaData.LoadSynchronous() : nullptr;
}

TArray<FString> UCPFastTravelAreaData::GetAreaIdOptions()
{
	TArray<FString> Options;
	if (const UCPFastTravelAreaData* Data = Get())
	{
		for (const FCPFastTravelArea& Area : Data->Areas)
		{
			if (!Area.AreaId.IsNone())
			{
				Options.Add(Area.AreaId.ToString());
			}
		}
	}
	return Options;
}

const FCPFastTravelArea* UCPFastTravelAreaData::FindArea(FName AreaId) const
{
	if (AreaId.IsNone()) return nullptr;

	return Areas.FindByPredicate([AreaId](const FCPFastTravelArea& Entry)
	{
		return Entry.AreaId == AreaId;
	});
}

#if WITH_EDITOR
UCPFastTravelAreaData* UCPFastTravelAreaData::GetMutable()
{
	return const_cast<UCPFastTravelAreaData*>(Get());
}

FCPFastTravelArea* UCPFastTravelAreaData::FindAreaMutable(FName AreaId)
{
	return const_cast<FCPFastTravelArea*>(FindArea(AreaId));
}
#endif
