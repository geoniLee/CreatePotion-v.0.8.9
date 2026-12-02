// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UI/Widgets/Base/CPBaseFixedWidget.h"
#include "CPTagCodexWidget.generated.h"

class UButton;
class USizeBox;
class UCPCodexSubsystem;
class UTextBlock;
class UVerticalBox;
class UCPCodexCombineRowWidget;
struct FCPTagCodexDisplayData;
struct FCPTagDefinitionRow;
/**
 * 
 */
UCLASS()
class CREATEPOTION_API UCPTagCodexWidget : public UCPBaseFixedWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void BindEvents() override;
	virtual void UnbindEvents() override;
	
private:
	UFUNCTION()
	void RebuildCombinations();
	
	UFUNCTION()
	void ShowPreviousSpread();
	
	UFUNCTION()
	void ShowNextSpread();
	
	void CacheUniqueCombinations(const TArray<FCPTagDefinitionRow*>& TagRows);
	FString MakeCombinationKey(const FGameplayTag& FirstTag, const FGameplayTag& SecondTag, const FGameplayTag& ResultTag) const;
	
	FCPTagCodexDisplayData MakeTagDisplayData(
		const FGameplayTag& Tag,
		const TArray<FCPTagDefinitionRow*>& TagRows) const;
private:
	UPROPERTY(EditDefaultsOnly, Category = "Codex|Tag")
	TSubclassOf<UCPCodexCombineRowWidget> CombinationRowWidgetClass;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_LeftTagCombinations;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_RightTagCombinations;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SB_LeftCombinationsPage;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SB_RightCombinationsPage;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_PreviousSpread;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_NextSpread;
	
	UPROPERTY(Transient)
	TObjectPtr<UCPCodexSubsystem> CodexSubsystem;
	
	int32 PageIndex;
	
	TOptional<double> ImageCombinationsHeight;
	TOptional<double> CombinationsHeight;
	
	TOptional<TArray<FString>> CachedCombinations;
};

