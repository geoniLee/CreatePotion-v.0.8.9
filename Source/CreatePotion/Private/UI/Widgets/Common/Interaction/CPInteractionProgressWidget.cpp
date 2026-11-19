// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Widgets/Common/Interaction/CPInteractionProgressWidget.h"
#include "Character/CPInteractionComponent.h"
#include "Character/CPToolHarvestComponent.h"
#include "Components/ProgressBar.h"

void UCPInteractionProgressWidget::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (ToolComponent && ToolComponent->IsUseProgressActive())
	{
		SetProgress(ToolComponent->GetUseProgress());
		ShowWidget();
	}
	
	else
	{
		ResetProgress();
		HideWidget();
	}
}


void UCPInteractionProgressWidget::SetProgress(float InProgress)
{
	if (!ProgressBar) return;
	
	const float ClampedProgress = FMath::Clamp(InProgress, 0.0f, 1.0f);
	
	ProgressBar->SetPercent(ClampedProgress);
}

void UCPInteractionProgressWidget::ResetProgress()
{
	SetProgress(0.f);
}

void UCPInteractionProgressWidget::BindEvents()
{
	Super::BindEvents();
	
	APawn* Pawn = GetOwningPlayerPawn();
	if (!Pawn) return;
	
	InteractionComponent = Pawn->FindComponentByClass<UCPInteractionComponent>();
	if (InteractionComponent)
	{
		InteractionComponent->OnInteractionProgressChanged.AddUniqueDynamic(this, &ThisClass::SetProgress);
		InteractionComponent->OnInteractionStarted.AddUniqueDynamic(this, &ThisClass::HandleInteractionStarted);
		InteractionComponent->OnInteractionCompleted.AddUniqueDynamic(this, &ThisClass::HandleInteractionEnded);
		InteractionComponent->OnInteractionCancelled.AddUniqueDynamic(this, &ThisClass::HandleInteractionEnded);
	}
	ToolComponent = Pawn->FindComponentByClass<UCPToolHarvestComponent>();
	if (ToolComponent)
	{
		ToolComponent->OnToolUseStarted.AddUniqueDynamic(this, &ThisClass::HandleToolUseStarted);
		ToolComponent->OnToolUseProgress.AddUniqueDynamic(this, &ThisClass::SetProgress);
		ToolComponent->OnToolUseFinished.AddUniqueDynamic(this, &ThisClass::HandleToolUseFinished);
	}
}

void UCPInteractionProgressWidget::UnbindEvents()
{
	Super::UnbindEvents();
	
	if (InteractionComponent)
	{
		InteractionComponent->OnInteractionProgressChanged.RemoveAll(this);
		InteractionComponent->OnInteractionStarted.RemoveAll(this);
		InteractionComponent->OnInteractionCompleted.RemoveAll(this);
		InteractionComponent->OnInteractionCancelled.RemoveAll(this);
		InteractionComponent = nullptr;
	}
	
	if (ToolComponent)
	{
		ToolComponent->OnToolUseStarted.RemoveAll(this);
		ToolComponent->OnToolUseProgress.RemoveAll(this);
		ToolComponent->OnToolUseFinished.RemoveAll(this);
		ToolComponent = nullptr;
	}
}

void UCPInteractionProgressWidget::HandleInteractionStarted()
{
	if (InteractionComponent && InteractionComponent->IsCustomSessionActive()) HideWidget();
	
	else ShowWidget();
}

void UCPInteractionProgressWidget::HandleInteractionEnded()
{
	ResetProgress();
	HideWidget();
}

void UCPInteractionProgressWidget::HandleToolUseStarted()
{
	ResetProgress();
	ShowWidget();
}

void UCPInteractionProgressWidget::HandleToolUseFinished(bool bApplied)
{
	ResetProgress();
	HideWidget();
}
