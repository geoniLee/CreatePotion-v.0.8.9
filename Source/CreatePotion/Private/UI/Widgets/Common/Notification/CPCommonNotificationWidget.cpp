// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Notification/CPCommonNotificationWidget.h"
#include "Components/TextBlock.h"

void UCPCommonNotificationWidget::SetNotificationText(const FText& InText)
{
	if (TextBlock_Notification)
	{
		TextBlock_Notification->SetText(InText);
	}
}

void UCPCommonNotificationWidget::ShowNotification()
{
	AddToViewport(NotificationZOrder);
	SetAutoClose(NotificationDuration);

	if (bUseSlideAnim){
		SlideState = ESlideState::In;
		SlideElapsed = 0.f;
		ApplySlide(0.f);
	}
}

void UCPCommonNotificationWidget::SetInputPrompt(ECPNotificationPrompt Prompt)
{
	if (InputPrompt_Codex)
	{
		InputPrompt_Codex->SetVisibility(Prompt == ECPNotificationPrompt::Codex
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (InputPrompt_Map)
	{
		InputPrompt_Map->SetVisibility(Prompt == ECPNotificationPrompt::Map
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UCPCommonNotificationWidget::RequestClose()
{
	AutoCloseRemaining = -1.f;

	// 슬라이드 업이 끝난 뒤 제거
	if (bUseSlideAnim && IsInViewport()){
		if (SlideState != ESlideState::Out){
			SlideState = ESlideState::Out;
			SlideElapsed = 0.f;
		}
		return;
	}
	RemoveFromParent();
}

void UCPCommonNotificationWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (SlideState == ESlideState::None) return;

	SlideElapsed += InDeltaTime;
	if (SlideState == ESlideState::In){
		// 감속하며 내려옴
		const float Alpha = FMath::Clamp(SlideElapsed / SlideInDuration, 0.f, 1.f);
		ApplySlide(1.f - FMath::Square(1.f - Alpha));
		if (Alpha >= 1.f) SlideState = ESlideState::None;
		return;
	}

	// 가속하며 올라감
	const float Alpha = FMath::Clamp(SlideElapsed / SlideOutDuration, 0.f, 1.f);
	ApplySlide(1.f - FMath::Square(Alpha));
	if (Alpha >= 1.f){
		SlideState = ESlideState::None;
		RemoveFromParent();
	}
}

void UCPCommonNotificationWidget::ApplySlide(float Alpha)
{
	// Alpha 0 = 위로 숨은 상태(투명), 1 = 제자리
	SetRenderTranslation(FVector2D(0.f, -SlideDistance * (1.f - Alpha)));
	SetRenderOpacity(Alpha);
}
