// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPNPCCodexWidget.generated.h"

class UCPNPCQuestButtonWidget;
class UCPQuestStampCardWidget;
class UImage;
class UScrollBox;
class UTextBlock;
class UCPNPCDataAsset;
/**
 * 
 */
UCLASS()
class CREATEPOTION_API UCPNPCCodexWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Codex|NPC")
	void SetNPCData(UCPNPCDataAsset* InNPCData);
	
protected:
	virtual void BindEvents() override;
	virtual void UnbindEvents() override;

private:
	void RefreshCodex();
	void RefreshCompletedQuestButtons();
	void RefreshNPCDescription();
	void SetQuestDescription(FName QuestID);
	void RefreshQuestStampCard();
	
	UFUNCTION()
	void HandleQuestButtonClicked(FName QuestID);
	
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_NPC;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Name;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_QuestTitle;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Description;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> SB_Quest;

	// 선택: 없으면 무시
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCPQuestStampCardWidget> QuestStampCard;

	UPROPERTY(EditDefaultsOnly, Category = "Codex|NPC")
	TSubclassOf<UCPNPCQuestButtonWidget> QuestButtonWidgetClass;
	
	UPROPERTY(EditAnywhere, Category = "Codex|NPC")
	TObjectPtr<UStringTable> NPCStringTable;
	
	UPROPERTY()
	TObjectPtr<UCPNPCDataAsset> CurrentNPCData;
	
	UPROPERTY()
	FName FocusQuestID = NAME_None;
	
	UPROPERTY()
	TArray<TObjectPtr<UCPNPCQuestButtonWidget>> QuestButtons;
};
