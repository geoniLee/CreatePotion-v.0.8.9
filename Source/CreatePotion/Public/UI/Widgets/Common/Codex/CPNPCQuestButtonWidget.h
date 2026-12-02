// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPNPCQuestButtonWidget.generated.h"

class UTextBlock;
class UButton;
class UImage;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNPCQuestButtonClicked, FName, QuestID);

UCLASS()
class CREATEPOTION_API UCPNPCQuestButtonWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()
	
public:
	virtual void BindEvents() override;
	virtual void UnbindEvents() override;
	
	void SetQuest(FName InQuestID, const FText& InQuestTitle);
	void ApplyFocusState(FName FocusedQuestID);
	
private:
	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleHovered();

	UFUNCTION()
	void HandleUnhovered();

	UFUNCTION()
	void HandlePressed();

	UFUNCTION()
	void HandleReleased();

	// 포커스/hover/pressed 상태에 맞게 라벨 색과 강조 이미지 갱신
	void ApplyVisualState();

public:
	UPROPERTY(BlueprintAssignable, Category = "Codex|NPC")
	FOnNPCQuestButtonClicked OnNPCQuestButtonClicked;
	
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Quest;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_QuestTitle;
	
	// 선택: 스탬프 칸 hover/pressed 강조 이미지 (없으면 무시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_Hover;

	UPROPERTY(EditAnywhere, Category = "Codex|NPC|Hover")
	FLinearColor HoverTextColor = FLinearColor(0.491f, 0.194f, 0.132f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Codex|NPC|Hover", meta = (ClampMin = "0", ClampMax = "1"))
	float HoverOpacity = 0.4f;

	UPROPERTY(EditAnywhere, Category = "Codex|NPC|Hover", meta = (ClampMin = "0", ClampMax = "1"))
	float PressedOpacity = 0.7f;

	UPROPERTY(EditAnywhere, Category = "Codex|NPC|Hover", meta = (ClampMin = "0.1"))
	float HoverScale = 1.1f;

	UPROPERTY(EditAnywhere, Category = "Codex|NPC|Hover", meta = (ClampMin = "0.1"))
	float PressedScale = 0.9f;

	UPROPERTY()
	FName QuestID = NAME_None;

	bool bFocused = false;
	bool bHovered = false;
	bool bPressed = false;
};
