// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseFixedWidget.h"
#include "CPInteractionPromptWidget.generated.h"

enum class ECPInteractionDisplayState : uint8;
class UTextBlock;
class UImage;
class UWidgetAnimation;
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

	// 등장 애니메이션 재생 (Anim_Show 없으면 무시)
	void PlayShowAnimation();

	// 퇴장 애니메이션 재생 후 길이(초) 반환. 애니메이션이 없으면 0
	// Anim_Hide 가 없으면 Anim_Show 를 역재생
	float PlayHideAnimation();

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

	// 페이드 + 왼→오 슬라이드 등장
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Show;

	// 퇴장 (선택). 없으면 Anim_Show 역재생
	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> Anim_Hide;

	// 화면에 붙기 전(Construct 전)에 요청된 등장 애니메이션
	bool bPendingShowAnimation = false;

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