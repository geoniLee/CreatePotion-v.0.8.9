// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Codex/CPNPCQuestButtonWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UCPNPCQuestButtonWidget::BindEvents()
{
	Super::BindEvents();

	if (Btn_Quest){
		Btn_Quest->OnClicked.AddDynamic(this, &UCPNPCQuestButtonWidget::HandleButtonClicked);
		Btn_Quest->OnHovered.AddDynamic(this, &UCPNPCQuestButtonWidget::HandleHovered);
		Btn_Quest->OnUnhovered.AddDynamic(this, &UCPNPCQuestButtonWidget::HandleUnhovered);
		Btn_Quest->OnPressed.AddDynamic(this, &UCPNPCQuestButtonWidget::HandlePressed);
		Btn_Quest->OnReleased.AddDynamic(this, &UCPNPCQuestButtonWidget::HandleReleased);
	}
	ApplyVisualState();
}

void UCPNPCQuestButtonWidget::UnbindEvents()
{
	if (Btn_Quest){
		Btn_Quest->OnClicked.RemoveDynamic(this, &UCPNPCQuestButtonWidget::HandleButtonClicked);
		Btn_Quest->OnHovered.RemoveDynamic(this, &UCPNPCQuestButtonWidget::HandleHovered);
		Btn_Quest->OnUnhovered.RemoveDynamic(this, &UCPNPCQuestButtonWidget::HandleUnhovered);
		Btn_Quest->OnPressed.RemoveDynamic(this, &UCPNPCQuestButtonWidget::HandlePressed);
		Btn_Quest->OnReleased.RemoveDynamic(this, &UCPNPCQuestButtonWidget::HandleReleased);
	}
	Super::UnbindEvents();
}

void UCPNPCQuestButtonWidget::SetQuest(FName InQuestID, const FText& InQuestTitle)
{
	QuestID = InQuestID;
	if (Txt_QuestTitle){
		Txt_QuestTitle->SetText(InQuestTitle);
	}
}

void UCPNPCQuestButtonWidget::ApplyFocusState(FName FocusedQuestID)
{
	bFocused = (QuestID == FocusedQuestID);
	ApplyVisualState();
}

void UCPNPCQuestButtonWidget::HandleButtonClicked()
{
	OnNPCQuestButtonClicked.Broadcast(QuestID);
}

void UCPNPCQuestButtonWidget::HandleHovered()
{
	bHovered = true;
	ApplyVisualState();
}

void UCPNPCQuestButtonWidget::HandleUnhovered()
{
	bHovered = false;
	bPressed = false;
	ApplyVisualState();
}

void UCPNPCQuestButtonWidget::HandlePressed()
{
	bPressed = true;
	ApplyVisualState();
}

void UCPNPCQuestButtonWidget::HandleReleased()
{
	bPressed = false;
	ApplyVisualState();
}

void UCPNPCQuestButtonWidget::ApplyVisualState()
{
	if (Txt_QuestTitle){
		// 선택된 퀘스트 색이 hover보다 우선
		const FLinearColor TextColor = bFocused ? FLinearColor::FromSRGBColor(FColor(240, 69, 19, 255))
			: (bHovered ? HoverTextColor : FLinearColor::Black);
		Txt_QuestTitle->SetColorAndOpacity(TextColor);
	}

	if (Img_Hover){
		Img_Hover->SetVisibility(bHovered ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		Img_Hover->SetRenderOpacity(bPressed ? PressedOpacity : HoverOpacity);
		const float Scale = bPressed ? PressedScale : HoverScale;
		Img_Hover->SetRenderScale(FVector2D(Scale, Scale));
	}
}
