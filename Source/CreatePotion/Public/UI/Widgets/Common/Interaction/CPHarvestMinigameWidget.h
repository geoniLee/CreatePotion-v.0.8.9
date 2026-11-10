#pragma once

#include "CoreMinimal.h"
#include "Interaction/CPInteractionSessionTypes.h"
#include "UI/Widgets/Base/CPBaseFixedWidget.h"
#include "CPHarvestMinigameWidget.generated.h"

class UCanvasPanel;
class UBorder;
class UTextBlock;

UCLASS()
class CREATEPOTION_API UCPHarvestMinigameWidget : public UCPBaseFixedWidget
{
	GENERATED_BODY()
	
public:
	void UpdateView(const FCPHarvestSessionView& View);
	
protected:
	virtual void NativeOnInitialized() override;
	
private:
	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Canvas;
	UPROPERTY(Transient) TObjectPtr<UBorder> Track;
	UPROPERTY(Transient) TObjectPtr<UBorder> Zone;
	UPROPERTY(Transient) TObjectPtr<UBorder> MinigameCursor;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Title;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> SequenceText;
};
