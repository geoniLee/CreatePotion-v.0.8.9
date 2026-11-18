// CPDropZoneWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "CPDropZoneWidget.generated.h"

UCLASS()
class CREATEPOTION_API UCPDropZoneWidget : public UCPGridSlotWidgetBase
{
	GENERATED_BODY()
	
	virtual UCPContainerMainWidget* GetContainerWidget() const override;
	virtual bool HandleLeftClickOnly() override;
};
