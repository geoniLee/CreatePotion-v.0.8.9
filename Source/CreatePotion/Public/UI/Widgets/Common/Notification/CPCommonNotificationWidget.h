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
	UPROPERTY(meta = (BindWidget))
	UTextBlock* TextBlock_Notification;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InputPrompt_Codex;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InputPrompt_Map;
	
	UPROPERTY(EditDefaultsOnly, Category = "Notification")
	float NotificationDuration = 2.f;
	
	FTimerHandle AutoCloseTimerHandle;
	
private:
	static constexpr int NotificationZOrder = 1000;
};
