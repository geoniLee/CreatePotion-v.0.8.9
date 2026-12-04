// CPPotionEffectTimerRowWidget.h

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CPPotionEffectTimerRowWidget.generated.h"

class UProgressBar;
class UTextBlock;

/**
 * 플레이어에게 적용 중인 포션 효과 하나의 남은 시간을 표시하는 행
 */
UCLASS()
class CREATEPOTION_API UCPPotionEffectTimerRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// StartTime은 World->GetTimeSeconds() 기준
	void SetEffectData(const FText& EffectName, const FLinearColor& EffectColor, float InDurationSeconds, double InStartTime);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_EffectName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_RemainingTime;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> PB_Remaining;

private:
	void RefreshRemaining();

	float DurationSeconds = 0.f;
	double StartTime = 0.0;
	// 같은 초일 때 텍스트 갱신 생략
	int32 LastDisplayedSeconds = INDEX_NONE;
};
