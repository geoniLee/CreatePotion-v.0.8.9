// CPNewPotionNotifWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBasePopupWidget.h"
#include "Types/CPItemInstanceTypes.h"
#include "CPNewPotionNotifWidget.generated.h"

class UCPItemSlotWidget;
class UTextBlock;

// 처음 제작한 포션을 처음 집었을 때 표시하는 팝업
UCLASS()
class CREATEPOTION_API UCPNewPotionNotifWidget : public UCPBasePopupWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Popup|NewPotion")
	void SetNewPotion(const FCPItemInstance& Potion);

protected:
	UPROPERTY(meta = (BindWidget))
	UCPItemSlotWidget* NewPotion;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* PotionName;

	// 자동 닫힘 시간 (0 = 직접 닫기)
	UPROPERTY(EditDefaultsOnly, Category = "Popup|NewPotion")
	float AutoCloseDuration = 0.f;
};
