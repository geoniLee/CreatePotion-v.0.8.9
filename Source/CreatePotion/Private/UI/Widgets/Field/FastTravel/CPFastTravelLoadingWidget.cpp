// CPFastTravelLoadingWidget.cpp

#include "UI/Widgets/Field/FastTravel/CPFastTravelLoadingWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/AudioComponent.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Field/FastTravel/CPFastTravelSubsystem.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UCPFastTravelLoadingWidget::UCPFastTravelLoadingWidget()
{
	InputMode = ECPInputMode::UIOnly;
	bCanCloseByEscape = false;
	ZOrder = 100;
}

void UCPFastTravelLoadingWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyTimeOfDayBackground();
	CurrentFrame = 0;
	FrameElapsed = 0.f;
	SetFrame(0);
}

void UCPFastTravelLoadingWidget::ApplyTimeOfDayBackground()
{
	if (!Background) return;

	UGameInstance* GameInstance = GetGameInstance();
	const UCPTimeSubsystem* TimeSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPTimeSubsystem>() : nullptr;
	const ECPTimePhase Phase = TimeSubsystem ? TimeSubsystem->GetCurrentPhase() : ECPTimePhase::Day;
	const bool bNight = (Phase == ECPTimePhase::Night || Phase == ECPTimePhase::Dawn);

	if (UTexture2D* Texture = bNight ? NightBackground : DayBackground)
	{
		Background->SetBrushFromTexture(Texture, false);
	}
}

void UCPFastTravelLoadingWidget::NativeDestruct()
{
	ClearTimers();
	if (GallopAudio) GallopAudio->Stop();
	GallopAudio = nullptr;
	if (NeighAudio) NeighAudio->Stop();
	NeighAudio = nullptr;
	Super::NativeDestruct();
}

void UCPFastTravelLoadingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (HorseFrames.Num() <= 1) return;

	FrameElapsed += InDeltaTime;
	while (FrameElapsed >= FrameInterval)
	{
		FrameElapsed -= FrameInterval;
		CurrentFrame = (CurrentFrame + 1) % HorseFrames.Num();
	}
	SetFrame(CurrentFrame);
}

bool UCPFastTravelLoadingWidget::HandleEscape()
{
	// 이동 중에는 닫지 않음
	return true;
}

void UCPFastTravelLoadingWidget::StartTravel(const FVector& Location, float Yaw)
{
	if (bTravelStarted) return;
	bTravelStarted = true;

	PendingLocation = Location;
	PendingYaw = Yaw;

	if (GallopSound) GallopAudio = UGameplayStatics::SpawnSound2D(this, GallopSound);
	if (NeighSound)
	{
		UWorld* World = GetWorld();
		if (NeighDelay > 0.f && World)
		{
			World->GetTimerManager().SetTimer(NeighTimerHandle,
				FTimerDelegate::CreateUObject(this, &UCPFastTravelLoadingWidget::PlayNeigh), NeighDelay, false);
		}
		else
		{
			PlayNeigh();
		}
	}

	const float Duration = PlayFade(FadeIn, FallbackFadeTime);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StepTimerHandle,
			FTimerDelegate::CreateUObject(this, &UCPFastTravelLoadingWidget::HandleFadeInFinished),
			FMath::Max(Duration, KINDA_SMALL_NUMBER), false);
	}
}

void UCPFastTravelLoadingWidget::HandleFadeInFinished()
{
	// 화면이 완전히 가려진 뒤 이동
	UGameInstance* GameInstance = GetGameInstance();
	UCPFastTravelSubsystem* FastTravel = GameInstance ? GameInstance->GetSubsystem<UCPFastTravelSubsystem>() : nullptr;
	if (!FastTravel || !FastTravel->TravelTo(PendingLocation, PendingYaw, GetOwningPlayerPawn()))
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravel] 로딩 화면 이동 실패: %s"), *PendingLocation.ToString());
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StepTimerHandle,
			FTimerDelegate::CreateUObject(this, &UCPFastTravelLoadingWidget::HandleMinDisplayFinished),
			FMath::Max(MinDisplayTime, KINDA_SMALL_NUMBER), false);
	}
}

void UCPFastTravelLoadingWidget::HandleMinDisplayFinished()
{
	const float Duration = PlayFade(FadeOut, FallbackFadeTime);
	if (GallopAudio) GallopAudio->FadeOut(Duration, 0.f);
	if (NeighAudio) NeighAudio->FadeOut(Duration, 0.f);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(StepTimerHandle,
			FTimerDelegate::CreateUObject(this, &UCPFastTravelLoadingWidget::HandleFadeOutFinished),
			FMath::Max(Duration, KINDA_SMALL_NUMBER), false);
	}
}

void UCPFastTravelLoadingWidget::HandleFadeOutFinished()
{
	RequestClose();
}

float UCPFastTravelLoadingWidget::PlayFade(UWidgetAnimation* Animation, float FallbackTime)
{
	if (!Animation) return FallbackTime;

	PlayAnimation(Animation);
	return Animation->GetEndTime() - Animation->GetStartTime();
}

void UCPFastTravelLoadingWidget::SetFrame(int32 Index)
{
	if (!HorseImage || !HorseFrames.IsValidIndex(Index) || !HorseFrames[Index]) return;

	// 크기는 WBP에서 지정한 브러시 크기 유지
	HorseImage->SetBrushFromTexture(HorseFrames[Index], false);
}

void UCPFastTravelLoadingWidget::PlayNeigh()
{
	NeighAudio = UGameplayStatics::SpawnSound2D(this, NeighSound);
}

void UCPFastTravelLoadingWidget::ClearTimers()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StepTimerHandle);
		World->GetTimerManager().ClearTimer(NeighTimerHandle);
	}
}
