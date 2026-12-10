// CPFastTravelLoadingWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBasePopupWidget.h"
#include "CPFastTravelLoadingWidget.generated.h"

class UImage;
class UAudioComponent;
class USoundBase;
class UTexture2D;
class UWidgetAnimation;

/**
 * 빠른 이동 로딩 화면
 * - 페이드 인 -> 텔레포트 -> 최소 표시 시간 대기 -> 페이드 아웃 -> 닫기
 * - HorseFrames가 있으면 HorseImage에 프레임을 순서대로 표시 (비어 있으면 WBP 브러시 그대로)
 * - 진행 중에는 ESC로 닫히지 않음
 */
UCLASS()
class CREATEPOTION_API UCPFastTravelLoadingWidget : public UCPBasePopupWidget
{
	GENERATED_BODY()

public:
	UCPFastTravelLoadingWidget();

	// 로딩 화면 뒤에서 Location(X/Y 기준 지면)으로 이동
	UFUNCTION(BlueprintCallable, Category = "FastTravel")
	void StartTravel(const FVector& Location, float Yaw);

	virtual bool HandleEscape() override;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 현재 시간대에 맞는 배경 지정 (BP_LevelGate_New SetLoadingScreen과 동일: Night/Dawn = 밤)
	void ApplyTimeOfDayBackground();

	void HandleFadeInFinished();
	void HandleMinDisplayFinished();
	void HandleFadeOutFinished();

	// 애니메이션이 있으면 재생하고 길이 반환, 없으면 Fallback 반환
	float PlayFade(UWidgetAnimation* Animation, float FallbackTime);

	void SetFrame(int32 Index);

	void ClearTimers();

	void PlayNeigh();

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Background;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> HorseImage;

	// 낮 배경 (Morning / Day)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Background")
	TObjectPtr<UTexture2D> DayBackground;

	// 밤 배경 (Night / Dawn)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Background")
	TObjectPtr<UTexture2D> NightBackground;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> FadeIn;

	UPROPERTY(Transient, meta = (BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> FadeOut;

	// 달리는 말 프레임 (순서대로 반복)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Animation")
	TArray<TObjectPtr<UTexture2D>> HorseFrames;

	// 프레임 간격 (초)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Animation", meta = (ClampMin = "0.01"))
	float FrameInterval = 0.06f;

	// 이동 후 로딩 화면을 유지할 최소 시간 (초)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel", meta = (ClampMin = "0.0"))
	float MinDisplayTime = 1.5f;

	// 로딩 중 재생할 말발굽 소리 (FadeOut과 함께 페이드아웃)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Sound")
	TObjectPtr<USoundBase> GallopSound;

	// 이동 시작 시 한 번 재생할 말 울음 소리
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Sound")
	TObjectPtr<USoundBase> NeighSound;

	// StartTravel 후 울음 소리까지 지연 (초, 0 = 즉시)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Sound", meta = (ClampMin = "0.0"))
	float NeighDelay = 0.f;

	// FadeIn/FadeOut 애니메이션이 없을 때 대기 시간
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel", meta = (ClampMin = "0.0"))
	float FallbackFadeTime = 0.3f;

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> GallopAudio;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> NeighAudio;

	FVector PendingLocation = FVector::ZeroVector;
	float PendingYaw = 0.f;
	bool bTravelStarted = false;

	int32 CurrentFrame = 0;
	float FrameElapsed = 0.f;

	FTimerHandle StepTimerHandle;
	FTimerHandle NeighTimerHandle;
};
