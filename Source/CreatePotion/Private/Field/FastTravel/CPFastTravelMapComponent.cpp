// CPFastTravelMapComponent.cpp

#include "Field/FastTravel/CPFastTravelMapComponent.h"

#include "EnhancedInputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UI/Widgets/Field/FastTravel/CPFastTravelMapWidget.h"

UCPFastTravelMapComponent::UCPFastTravelMapComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	AllowedLevelNames.Add(TEXT("NewFieldLevel"));
	AllowedLevelNames.Add(TEXT("NewFieldLevel_LD"));
}

void UCPFastTravelMapComponent::BeginPlay()
{
	Super::BeginPlay();

	BindRetryCount = 0;
	GetWorld()->GetTimerManager().SetTimer(
		InputBindingTimerHandle,
		this,
		&UCPFastTravelMapComponent::TryBindInput,
		0.1f,
		true
	);
}

void UCPFastTravelMapComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InputBindingTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void UCPFastTravelMapComponent::TryBindInput()
{
	if (!ToggleMapAction)
	{
		GetWorld()->GetTimerManager().ClearTimer(InputBindingTimerHandle);
		return;
	}

	// 플레이어가 조종하는 폰에서만 바인딩
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	if (PC && PC->InputComponent)
	{
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PC->InputComponent))
		{
			EnhancedInputComponent->BindAction(ToggleMapAction, ETriggerEvent::Started, this, &UCPFastTravelMapComponent::ToggleMap);
			GetWorld()->GetTimerManager().ClearTimer(InputBindingTimerHandle);
		}
		return;
	}

	// 약 5초가 지나도 안 되면 포기
	if (++BindRetryCount >= 50)
	{
		GetWorld()->GetTimerManager().ClearTimer(InputBindingTimerHandle);
	}
}

void UCPFastTravelMapComponent::ToggleMap()
{
	if (!MapWidgetClass || !IsMapAllowedInCurrentLevel()) return;

	UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UCPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UCPUIManagerSubsystem>() : nullptr;
	if (!UIManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravel] UIManager 없음"));
		return;
	}

	UIManager->ToggleWidget(MapWidgetClass);
}

bool UCPFastTravelMapComponent::IsMapAllowedInCurrentLevel() const
{
	if (AllowedLevelNames.IsEmpty()) return true;

	// PIE 접두사(UEDPIE_0_) 제거된 이름
	const FName LevelName(*UGameplayStatics::GetCurrentLevelName(this, true));
	return AllowedLevelNames.Contains(LevelName);
}
