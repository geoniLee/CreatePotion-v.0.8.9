// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseFixedWidget.h"
#include "CPInteractionPromptWidget.generated.h"

enum class ECPInteractionDisplayState : uint8;
class UTextBlock;
class UImage;
/**
 * 
 */
UCLASS()
class CREATEPOTION_API UCPInteractionPromptWidget : public UCPBaseFixedWidget
{
	GENERATED_BODY()
	
public:
	void SetInputKeyVisible(bool bVisible);
	
	// UI 텍스트 설정
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void UpdateUI(const FText& Prompt, const FName& TargetName, ECPInteractionDisplayState DisplayState);

protected:
	void NativeConstruct() override;
	
	virtual void ApplyDisplayStateColors(ECPInteractionDisplayState DisplayState);

protected:	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_InputKey;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_ActorName;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_InteractionPrompt;
	
	// 사용할 수 없는 대상의 글자 색상을 WBP 기본값에서 조정
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Interaction|Style")
	FLinearColor DisabledTextColor = FLinearColor::FromSRGBColor(FColor(140, 140, 140));

	// 사용할 수 없는 대상의 키 아이콘 알파 배율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Interaction|Style", meta=(ClampMin="0", ClampMax="1"))
	float DisabledInputKeyOpacity = 0.3f;
	
private:
	FLinearColor DefaultInputKeyColor;
	FSlateColor DefaultActorNameTextColor;
	FSlateColor DefaultInteractionPromptTextColor;

	bool bDefaultColorsCached = false;
	
	void CacheDefaultColors();
};