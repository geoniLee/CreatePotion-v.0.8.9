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
	RemoveFromParent();
}
