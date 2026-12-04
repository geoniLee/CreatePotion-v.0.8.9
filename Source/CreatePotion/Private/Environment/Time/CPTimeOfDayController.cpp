#include "Environment/Time/CPTimeOfDayController.h"

#include "NiagaraFunctionLibrary.h"
#include "NiagaraParameterCollection.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Curves/CurveFloat.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace CPTimeOfDay
{
	// 하루 = 24시간 = 1440분
	constexpr double MinutesPerDay = 1440.0;
}

ACPTimeOfDayController::ACPTimeOfDayController()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetupAttachment(Root);

	MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("MoonLight"));
	MoonLight->SetupAttachment(Root);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);

	SkyAtmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("SkyAtmosphere"));
	SkyAtmosphere->SetupAttachment(Root);

	HeightFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("HeightFog"));
	HeightFog->SetupAttachment(Root);

	VolumetricCloud = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricCloud"));
	VolumetricCloud->SetupAttachment(Root);

	SkySphere = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkySphere"));
	SkySphere->SetupAttachment(Root);

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
}

void ACPTimeOfDayController::BeginPlay()
{
	Super::BeginPlay();

	SkyMaterial = SkySphere->CreateDynamicMaterialInstance(0);

	if (EnvironmentNiagaraParameter)
	{
		EnvironmentNiagaraInstance = UNiagaraFunctionLibrary::GetNiagaraParameterCollection(this, EnvironmentNiagaraParameter);
	}

	const UGameInstance* GI = GetGameInstance();
	TimeSubsystem = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
	if (!TimeSubsystem) return;

	TargetGameMinutes = TimeSubsystem->GetTotalWorldMinutes();
	VisualGameMinutes = TargetGameMinutes;
	ApplyTimeOfDay(VisualGameMinutes);

	TimeSubsystem->OnTimeChanged.AddDynamic(this, &ACPTimeOfDayController::HandleTimeChanged);

	GetWorldTimerManager().SetTimer(
		VisualUpdateTimerHandle,
		this,
		&ACPTimeOfDayController::UpdateVisualTime,
		VisualUpdateInterval,
		true);
}

void ACPTimeOfDayController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(VisualUpdateTimerHandle);

	if (TimeSubsystem)
	{
		TimeSubsystem->OnTimeChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ACPTimeOfDayController::HandleTimeChanged(int64 NewMinutes)
{
	const double Difference = FMath::Abs(static_cast<double>(NewMinutes) - TargetGameMinutes);

	TargetGameMinutes = static_cast<double>(NewMinutes);

	// 시간 점프(수면, 세이브 로드 등)는 보간 없이 바로 반영
	if (Difference > SnapThresholdMinutes)
	{
		VisualGameMinutes = TargetGameMinutes;
		ApplyTimeOfDay(VisualGameMinutes);
	}
}

void ACPTimeOfDayController::UpdateVisualTime()
{
	if (FMath::IsNearlyEqual(VisualGameMinutes, TargetGameMinutes)) return;

	VisualGameMinutes = FMath::FInterpTo(
		VisualGameMinutes,
		TargetGameMinutes,
		static_cast<double>(VisualUpdateInterval),
		static_cast<double>(VisualInterpSpeed));

	ApplyTimeOfDay(VisualGameMinutes);
}

void ACPTimeOfDayController::ApplyTimeOfDay(double GameMinutes)
{
	const double DayAlpha = FMath::Fmod(GameMinutes, CPTimeOfDay::MinutesPerDay) / CPTimeOfDay::MinutesPerDay;
	const float SunPitch = SunPitchOffset + static_cast<float>(DayAlpha * 360.0);
	const float MoonPitch = SunPitch + 180.f;

	SunLight->SetWorldRotation(FRotator(SunPitch, SunYaw, 0.f));
	MoonLight->SetWorldRotation(FRotator(MoonPitch, SunYaw, 0.f));

	if (SkyMaterial)
	{
		const float SkyIntensity = FMath::GetMappedRangeValueClamped(
			SkyIntensitySunHeightRange,
			FVector2D(0.0, 1.0),
			FMath::Sin(FMath::DegreesToRadians(SunPitch)));

		SkyMaterial->SetScalarParameterValue(SkyIntensityParameterName, SkyIntensity);
	}

	if (SkyLightIntensityCurve)
	{
		SkyLight->SetIntensity(SkyLightIntensityCurve->GetFloatValue(DayAlpha));
	}

	if (EnvironmentNiagaraInstance && FireflyCurve)
	{
		const float NightFactor = FMath::Clamp(FireflyCurve->GetFloatValue(DayAlpha), 0.f, 1.f);
		EnvironmentNiagaraInstance->SetFloatParameter(NightFactorParameterName.ToString(), NightFactor);
	}
}
