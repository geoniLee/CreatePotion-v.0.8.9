// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBasePopupWidget.h"
#include "CPCommonNotificationWidget.generated.h"

class UTextBlock;
class UWidget;

// 알림 하단에 표시할 입력 안내
UENUM(BlueprintType)
enum class ECPNotificationPrompt : uint8
{
	None,
	Codex,
	Map
};

/**
 *
 */
UCLASS()
class CREATEPOTION_API UCPCommonNotificationWidget : public UCPBasePopupWidget
{
	GENERATED_BODY()
public:
	
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void SetNotificationText(const FText& InText);
	
	// 자동 소멸 시간 ( 0 = 자동 소멸 안 함 )
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void ShowNotification();
	
	void RequestClose() override;

	// 하단 입력 안내 선택 (호출하지 않으면 WBP 기본값 = Codex)
	UFUNCTION(BlueprintCallable, Category = "Notification")
	void SetInputPrompt(ECPNotificationPrompt Prompt);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* TextBlock_Notification;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InputPrompt_Codex;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InputPrompt_Map;
	
	UPROPERTY(EditDefaultsOnly, Category = "Notification")
	float NotificationDuration = 2.f;

	// 열릴 때 위에서 슬라이드 다운, 닫힐 때 슬라이드 업 (기본 꺼짐: WBP에서 켬)
	UPROPERTY(EditDefaultsOnly, Category = "Notification|Anim")
	bool bUseSlideAnim = false;

	// 슬라이드 이동 거리 (위쪽으로 이만큼 떨어진 곳에서 시작)
	UPROPERTY(EditDefaultsOnly, Category = "Notification|Anim", meta = (EditCondition = "bUseSlideAnim", ClampMin = "0"))
	float SlideDistance = 40.f;

	UPROPERTY(EditDefaultsOnly, Category = "Notification|Anim", meta = (EditCondition = "bUseSlideAnim", ClampMin = "0.01"))
	float SlideInDuration = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Notification|Anim", meta = (EditCondition = "bUseSlideAnim", ClampMin = "0.01"))
	float SlideOutDuration = 0.2f;

	FTimerHandle AutoCloseTimerHandle;

private:
	void ApplySlide(float Alpha);

	enum class ESlideState : uint8 { None, In, Out };
	ESlideState SlideState = ESlideState::None;
	float SlideElapsed = 0.f;

	static constexpr int NotificationZOrder = 1000;
};
