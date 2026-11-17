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
	virtual void BindEvents() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	// 좌클릭으로만 닫힘. Preview(터널링)를 사용해 자식 슬롯 위젯이 클릭을 먼저 소비해도 닫히도록 함
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(meta = (BindWidget))
	UCPItemSlotWidget* NewPotion;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* PotionName;

	// 자동 닫힘 시간 (0 = 직접 닫기)
	UPROPERTY(EditDefaultsOnly, Category = "Popup|NewPotion")
	float AutoCloseDuration = 0.f;
};
