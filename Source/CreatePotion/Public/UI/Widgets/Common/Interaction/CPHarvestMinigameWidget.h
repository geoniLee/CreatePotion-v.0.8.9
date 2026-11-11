#pragma once

#include "CoreMinimal.h"
#include "Interaction/CPInteractionSessionTypes.h"
#include "UI/Widgets/Base/CPBaseFixedWidget.h"
#include "CPHarvestMinigameWidget.generated.h"

// 미니게임 표시 데이터를 WBP에 전달
UCLASS(Abstract, Blueprintable)
class CREATEPOTION_API UCPHarvestMinigameWidget : public UCPBaseFixedWidget
{
	GENERATED_BODY()
	
public:
	void UpdateView(const FCPHarvestSessionView& View);

protected:
	UFUNCTION(BlueprintImplementableEvent, Category="Harvest|View")
	void ReceiveView(const FCPHarvestSessionView& View);
	
	UPROPERTY(BlueprintReadOnly, Category="Harvest|View")
	FCPHarvestSessionView CurrentView;
};