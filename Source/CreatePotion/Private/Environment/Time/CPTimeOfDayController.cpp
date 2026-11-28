#include "Environment/Time/CPTimeOfDayController.h"

#include "NiagaraFunctionLibrary.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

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

	static ConstructorHelpers::FClassFinder<AActor> WallLanternFinder(
		TEXT("/Game/CreatePotion/Assets/Village/BP_/BP_MOD_lantern_wall_town_01"));
	WallLanternClass = WallLanternFinder.Class;
}

void ACPTimeOfDayController::BeginPlay()
{
	Super::BeginPlay();
	
	Material = SkySphere->CreateDynamicMaterialInstance(0);
	
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	
	TimeSubsystem = GI->GetSubsystem<UCPTimeSubsystem>();
	if (!TimeSubsystem) return;
	
	TargetGameMinutes = TimeSubsystem->GetTotalWorldMinutes();
	VisualGameMinutes = TargetGameMinutes;
	
	UpdateSunRotation(VisualGameMinutes);
	
	TimeSubsystem->OnTimeChanged.AddDynamic(this, &ACPTimeOfDayController::HandleTimeChanged);
	
	GetWorldTimerManager().SetTimer(
		VisualUpdateTimerHandle,
		this,
		&ACPTimeOfDayController::UpdateVisualTime,
		0.01f,
		true);
	
	if (EnvironmentNiagaraParameter)
	{
		EnvironmentNiagaraInstance = UNiagaraFunctionLibrary::GetNiagaraParameterCollection(this, EnvironmentNiagaraParameter);
	}

	// 벽 랜턴의 FLight와 설정된 Powar 값 저장
	if (WallLanternClass)
	{
		for (TActorIterator<AActor> It(GetWorld(), WallLanternClass); It; ++It)
		{
			TArray<UPrimitiveComponent*> Primitives;
			It->GetComponents(Primitives);
			for (UPrimitiveComponent* Primitive : Primitives)
			{
				const TArray<float>& Data = Primitive->GetCustomPrimitiveData().Data;
				if (Primitive->GetFName() == TEXT("FLight") && Data.IsValidIndex(5))
				{
					FakeLights.Emplace(Primitive, Data[5]);
				}
			}
		}
	}
	
	TimeSubsystem->OnTimePhaseChanged.AddDynamic(this, &ACPTimeOfDayController::HandleTimePhaseChanged);
	HandleTimePhaseChanged(TimeSubsystem->GetCurrentPhase());
}

void ACPTimeOfDayController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeSubsystem)
	{
		TimeSubsystem->OnTimeChanged.RemoveAll(this);
		TimeSubsystem->OnTimePhaseChanged.RemoveAll(this);
	}
	
	Super::EndPlay(EndPlayReason);
}

void ACPTimeOfDayController::HandleTimeChanged(int64 NewMinutes)
{
	const double Difference = FMath::Abs(static_cast<double>(NewMinutes) - TargetGameMinutes);
	
	TargetGameMinutes = NewMinutes;
	
	if (Difference > 1.0)
	{
		VisualGameMinutes = TargetGameMinutes;
		UpdateSunRotation(VisualGameMinutes);
	}
}

void ACPTimeOfDayController::UpdateSunRotation(double GameMinutes)
{
	if (!SunLight) return;
	
	constexpr double MinutesPerDay = 1440.0;

	const double MinutesOfDay = FMath::Fmod(GameMinutes, MinutesPerDay);
	const double DayAlpha = MinutesOfDay / MinutesPerDay;
	const float SunPitch = SunPitchOffset + static_cast<float>(DayAlpha * 360.0);
	const float MoonPitch = SunPitch + 180.f;
	
	if (SunLight)
	{
		SunLight->SetWorldRotation(FRotator(SunPitch, SunYaw, 0.f));
	}
	
	if (MoonLight)
	{
		MoonLight->SetWorldRotation(FRotator(MoonPitch, SunYaw, 0.f));
	}
	
	if (SkySphere)
	{
		if (Material)
		{
			float Intensity = FMath::GetMappedRangeValueClamped(
			FVector2D(-0.1f, 0.1f),
			FVector2D(0.f, 1.f),
			FMath::Sin(FMath::DegreesToRadians(SunPitch)));
				
			Material->SetScalarParameterValue(TEXT("SkyIntensity"), Intensity);
		}
	}
	
	if (SkyLight && SkyLightIntensityCurve)
	{
		const float SkyLightIntensity = SkyLightIntensityCurve->GetFloatValue(DayAlpha);
		
		SkyLight->SetIntensity(SkyLightIntensity);
	}
	
	if (EnvironmentNiagaraInstance && FireflyCurve)
	{
		const float NightFactor = FMath::Clamp(FireflyCurve->GetFloatValue(DayAlpha), 0.f, 1.f);
		
		EnvironmentNiagaraInstance->SetFloatParameter(TEXT("NightFactor"), NightFactor);
	}
}

void ACPTimeOfDayController::UpdateVisualTime()
{
	VisualGameMinutes = FMath::FInterpTo(
		VisualGameMinutes,
		TargetGameMinutes,
		0.01f,
		0.1f);
	
	UpdateSunRotation(VisualGameMinutes);
}

void ACPTimeOfDayController::HandleTimePhaseChanged(ECPTimePhase Phase)
{
	// 밤(18:00 ~ 05:59) = 설정된 값, 낮(06:00 ~ 17:59) = 0
	// GetCurrentPhase()는 18~24시에 Dawn, 0~6시에 Morning을 반환함
	const bool bOn = Phase == ECPTimePhase::Dawn || Phase == ECPTimePhase::Morning;
	
	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, float>& Light : FakeLights)
	{
		if (UPrimitiveComponent* Primitive = Light.Key.Get())
		{
			Primitive->SetCustomPrimitiveDataFloat(5, bOn ? Light.Value : 0.f);
		}
	}
}
