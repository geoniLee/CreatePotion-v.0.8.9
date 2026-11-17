// CPInventoryMainWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "CPInventoryMainWidget.generated.h"

class UCPToolSlotBarWidget;

UCLASS()
class CREATEPOTION_API UCPInventoryMainWidget : public UCPContainerMainWidget
{
	GENERATED_BODY()

public:
	virtual bool HandleEscape() override;
	
protected:
	virtual void HandleCloseRequested() override;

	virtual void NativeOnInitialized() override;

	// 창이 보이게 되면 도구 칸을 갱신하고, 숨겨지면 도구 상세 팝업을 닫음
	void HandleVisibilityChanged(ESlateVisibility InVisibility);

	// 격자 아래의 도구 칸 묶음(WBP에 없으면 nullptr)
	UPROPERTY(meta = (BindWidgetOptional))
	UCPToolSlotBarWidget* ToolSlotBar;
};
