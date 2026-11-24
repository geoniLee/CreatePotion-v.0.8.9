// CPPotionEffectTimerRowWidget.cpp

#include "UI/Widgets/Common/PotionEffect/CPPotionEffectTimerRowWidget.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void UCPPotionEffectTimerRowWidget::SetEffectData(const FText& EffectName, const FLinearColor& EffectColor, float InDurationSeconds, double InStartTime)
{
	DurationSeconds = InDurationSeconds;
	StartTime = InStartTime;
	LastDisplayedSeconds = INDEX_NONE;

	if (Txt_EffectName)
	{
		Txt_EffectName->SetText(EffectName);
		Txt_EffectName->SetColorAndOpacity(FSlateColor(EffectColor));
	}
	if (PB_Remaining)
	{
		PB_Remaining->SetFillColorAndOpacity(EffectColor);
	}

	RefreshRemaining();
}

void UCPPotionEffectTimerRowWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshRemaining();
}

void UCPPotionEffectTimerRowWidget::RefreshRemaining()
{
	const UWorld* World = GetWorld();
	if (!World || DurationSeconds <= 0.f) return;

	// 게임 시간 기준이라 일시정지 중에는 GA 타이머와 함께 멈춘다.
	const float Remaining = FMath::Max(0.f, DurationSeconds - static_cast<float>(World->GetTimeSeconds() - StartTime));

	if (PB_Remaining)
	{
		PB_Remaining->SetPercent(Remaining / DurationSeconds);
	}

	const int32 DisplaySeconds = FMath::CeilToInt(Remaining);
	if (Txt_RemainingTime && DisplaySeconds != LastDisplayedSeconds)
	{
		LastDisplayedSeconds = DisplaySeconds;
		Txt_RemainingTime->SetText(FText::FromString(FString::Printf(TEXT("%d:%02d"), DisplaySeconds / 60, DisplaySeconds % 60)));
	}
}
