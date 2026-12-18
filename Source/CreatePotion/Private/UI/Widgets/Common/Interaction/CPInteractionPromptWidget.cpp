// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Widgets/Common/Interaction/CPInteractionPromptWidget.h"
#include "Character/CPInteractionComponent.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Animation/WidgetAnimation.h"

void UCPInteractionPromptWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	// WBP의 원래 색상 저장
	CacheDefaultColors();

	// Construct 전에 요청된 등장 애니메이션을 지금 재생
	if (bPendingShowAnimation)
	{
		bPendingShowAnimation = false;
		PlayShowAnimation();
	}
}

void UCPInteractionPromptWidget::CacheDefaultColors()
{
	if (bDefaultColorsCached)
	{
		return;
	}

	if (!Image_InputKey || !TextBlock_ActorName || !TextBlock_InteractionPrompt)
	{
		return;
	}
	
	DefaultInputKeyColor = Image_InputKey->GetColorAndOpacity();
	DefaultActorNameTextColor = TextBlock_ActorName->GetColorAndOpacity();
	DefaultInteractionPromptTextColor = TextBlock_InteractionPrompt->GetColorAndOpacity();

	bDefaultColorsCached = true;
}

void UCPInteractionPromptWidget::ApplyDisplayStateColors(ECPInteractionDisplayState DisplayState)
{
	if (!bDefaultColorsCached)
	{
		CacheDefaultColors();
	}

	if (!bDefaultColorsCached)
	{
		return;
	}

	const bool bUnavailable = DisplayState == ECPInteractionDisplayState::Disabled;

	if (bUnavailable)
	{
		const FLinearColor UnavailableTextColor = DisabledTextColor;
		FLinearColor UnavailableInputKeyColor = DefaultInputKeyColor;
		UnavailableInputKeyColor.A *= FMath::Clamp(DisabledInputKeyOpacity, 0.f, 1.f);

		Image_InputKey->SetColorAndOpacity(UnavailableInputKeyColor);
		TextBlock_ActorName->SetColorAndOpacity(FSlateColor(UnavailableTextColor));
		TextBlock_InteractionPrompt->SetColorAndOpacity(FSlateColor(UnavailableTextColor));

		return;
	}

	// Enabled 상태가 되면 WBP에서 설정했던 원래 색상으로 복구
	//Border_InputKey->SetBrushColor(DefaultInputKeyBackgroundColor);
	Image_InputKey->SetColorAndOpacity(DefaultInputKeyColor);
	TextBlock_ActorName->SetColorAndOpacity(DefaultActorNameTextColor);
	TextBlock_InteractionPrompt->SetColorAndOpacity(DefaultInteractionPromptTextColor);
}

void UCPInteractionPromptWidget::UpdateUI(const FText& Prompt, const FName& TargetName, ECPInteractionDisplayState DisplayState)
{
	if (IsValid(TextBlock_ActorName))
	{
		if (TargetName.IsNone()){
			TextBlock_ActorName->SetText(FText::GetEmpty());	
		}else{
			TextBlock_ActorName->SetText(FText::FromName(TargetName));	
		}
	}
	
	if (IsValid(TextBlock_InteractionPrompt))
	{
		TextBlock_InteractionPrompt->SetText(Prompt);
	}
	
	ApplyDisplayStateColors(DisplayState);
}

void UCPInteractionPromptWidget::SetInputKeyVisible(bool bVisible)
{
    if (Image_InputKey) Image_InputKey->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

void UCPInteractionPromptWidget::PlayShowAnimation()
{
	if (!Anim_Show) return;

	// Screen 공간 WidgetComponent 는 숨김 시 위젯을 화면에서 제거함.
	// 화면에 붙기 전에 재생하면 애니메이션이 정리되며 투명도 0 으로 남으므로 Construct 이후로 미룸
	if (!GetCachedWidget().IsValid())
	{
		bPendingShowAnimation = true;
		return;
	}

	// 퇴장(역재생) 중 다시 바라보면 현재 위치에서 정방향 재생
	if (IsAnimationPlaying(Anim_Show))
	{
		PlayAnimation(Anim_Show, GetAnimationCurrentTime(Anim_Show), 1, EUMGSequencePlayMode::Forward);
		return;
	}

	StopAllAnimations();
	PlayAnimation(Anim_Show, 0.f, 1, EUMGSequencePlayMode::Forward);
}

float UCPInteractionPromptWidget::PlayHideAnimation()
{
	// 아직 화면에 붙지 않았으면 대기 중인 등장 취소 후 즉시 숨김
	if (!GetCachedWidget().IsValid())
	{
		bPendingShowAnimation = false;
		return 0.f;
	}

	if (Anim_Hide)
	{
		StopAllAnimations();
		PlayAnimation(Anim_Hide, 0.f, 1, EUMGSequencePlayMode::Forward);
		return Anim_Hide->GetEndTime();
	}

	if (Anim_Show)
	{
		// 등장 도중 퇴장 시 현재 위치에서 역재생
		const float Remaining = IsAnimationPlaying(Anim_Show) ? GetAnimationCurrentTime(Anim_Show) : Anim_Show->GetEndTime();
		PlayAnimation(Anim_Show, Anim_Show->GetEndTime() - Remaining, 1, EUMGSequencePlayMode::Reverse);
		return Remaining;
	}

	return 0.f;
}