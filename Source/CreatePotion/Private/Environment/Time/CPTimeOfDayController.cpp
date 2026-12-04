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
#include "Engine/Level.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameters.h"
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

	// 기본 대상: 가짜라이트(Powar), 마을 집·소품·창문 발광(Emission Color)
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> FakeLightFinder(
		TEXT("/Game/CreatePotion/Levels/TestLevel/CHH/M_/M_FakeLight.M_FakeLight"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> PBREmissionFinder(
		TEXT("/Game/CreatePotion/Assets/Village/M_/M_Master_PBR_Emission_town.M_Master_PBR_Emission_town"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OpaqueEmissionFinder(
		TEXT("/Game/CreatePotion/Assets/Village/M_/M_Master_opaque_Emission_town.M_Master_opaque_Emission_town"));

	auto AddTarget = [this](UMaterialInterface* InMaterial, const TCHAR* InParam, bool bInIsVector, int32 InCPDIndex = -1)
	{
		if (!InMaterial) return;
		FCPNightEmissiveTarget& Target = NightEmissiveTargets.AddDefaulted_GetRef();
		Target.BaseMaterial = InMaterial;
		Target.ParameterName = InParam;
		Target.bIsVector = bInIsVector;
		Target.CustomPrimitiveDataIndex = InCPDIndex;
	};

	AddTarget(FakeLightFinder.Object, TEXT("Powar"), false, 5);
	AddTarget(PBREmissionFinder.Object, TEXT("Emission Color"), true);
	AddTarget(OpaqueEmissionFinder.Object, TEXT("Emission Color"), true);
}

void ACPTimeOfDayController::BeginPlay()
{
	Super::BeginPlay();
	
	Material = SkySphere->CreateDynamicMaterialInstance(0);

	// 가짜라이트 수집 (이후 스트리밍으로 들어오는 레벨도 수집)
	{
		TArray<AActor*> Actors;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			Actors.Add(*It);
		}
		CollectFakeLights(Actors);

		LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ACPTimeOfDayController::HandleLevelAddedToWorld);
	}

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
}

void ACPTimeOfDayController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeSubsystem)
	{
		TimeSubsystem->OnTimeChanged.RemoveAll(this);
	}

	if (LevelAddedHandle.IsValid())
	{
		FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
		LevelAddedHandle.Reset();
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
	
	// 0 = 낮(해가 지평선 위), 1 = 밤
	const float NightIntensity = FMath::GetMappedRangeValueClamped(
		FVector2D(-0.1f, 0.1f),
		FVector2D(0.f, 1.f),
		FMath::Sin(FMath::DegreesToRadians(SunPitch)));

	if (SkySphere && Material)
	{
		Material->SetScalarParameterValue(TEXT("SkyIntensity"), NightIntensity);
	}

	UpdateFakeLights(NightIntensity);
	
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

void ACPTimeOfDayController::CollectFakeLights(const TArray<AActor*>& Actors)
{
	// 베이스 머티리얼 → 대상 설정
	TMap<const UMaterial*, TArray<const FCPNightEmissiveTarget*>> TargetsByBase;
	for (const FCPNightEmissiveTarget& Target : NightEmissiveTargets)
	{
		if (!Target.BaseMaterial || Target.ParameterName.IsNone()) continue;
		
		if (const UMaterial* Base = Target.BaseMaterial->GetBaseMaterial())
		{
			TargetsByBase.FindOrAdd(Base).Add(&Target);
		}
	}
	if (TargetsByBase.IsEmpty()) return;
	
	const int32 PrevCount = FakeLights.Num() + FakeLightCPDs.Num();

	// 파라미터가 Custom Primitive Data에 연결돼 있으면 그 인덱스
	auto FindCPDIndex = [](UMaterialInterface* SlotMaterial, const FCPNightEmissiveTarget* Target) -> int32
	{
		if (Target->CustomPrimitiveDataIndex >= 0) return Target->CustomPrimitiveDataIndex;

		FMaterialParameterMetadata Meta;
		const EMaterialParameterType Type = Target->bIsVector ? EMaterialParameterType::Vector : EMaterialParameterType::Scalar;
		if (SlotMaterial->GetParameterValue(Type, FMemoryImageMaterialParameterInfo(Target->ParameterName), Meta))
		{
			return Meta.PrimitiveDataIndex;
		}
		return INDEX_NONE;
	};

	// 컴포넌트의 Custom Primitive Data 원래값 저장
	auto TrackCPD = [this](UPrimitiveComponent* Primitive, UMaterialInterface* SlotMaterial, const FCPNightEmissiveTarget* Target, int32 DataIndex)
	{
		const bool bAlreadyTracked = FakeLightCPDs.ContainsByPredicate([Primitive, DataIndex](const FFakeLightCPDEntry& Entry)
		{
			return Entry.Component.Get() == Primitive && Entry.DataIndex == DataIndex;
		});
		if (bAlreadyTracked) return;

		const int32 NumFloats = Target->bIsVector ? 4 : 1;

		// 컴포넌트에 데이터가 없으면 셰이더는 머티리얼 기본값을 쓴다.
		// 한 칸만 쓰면 앞 칸(Color 등)이 0으로 채워지므로, 머티리얼 기본값으로 먼저 채워 둔다.
		if (Primitive->GetCustomPrimitiveData().Data.Num() < DataIndex + NumFloats)
		{
			TArray<float> Defaults = Primitive->GetCustomPrimitiveData().Data;
			Defaults.SetNumZeroed(DataIndex + NumFloats);
			TArray<bool> Filled;
			Filled.Init(false, Defaults.Num());
			for (int32 i = 0; i < Primitive->GetCustomPrimitiveData().Data.Num(); ++i) Filled[i] = true;

			auto FillFromMaterial = [&](EMaterialParameterType Type)
			{
				TMap<FMaterialParameterInfo, FMaterialParameterMetadata> Params;
				SlotMaterial->GetAllParametersOfType(Type, Params);
				for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Pair : Params)
				{
					FMaterialParameterMetadata Meta;
					if (!SlotMaterial->GetParameterValue(Type, FMemoryImageMaterialParameterInfo(Pair.Key), Meta)) continue;
					const int32 Base = Pair.Value.PrimitiveDataIndex;
					if (Base < 0) continue;

					if (Type == EMaterialParameterType::Scalar)
					{
						if (Defaults.IsValidIndex(Base) && !Filled[Base]) { Defaults[Base] = Meta.Value.AsScalar(); Filled[Base] = true; }
					}
					else
					{
						const FLinearColor Color = Meta.Value.AsLinearColor();
						const float Comps[4] = { Color.R, Color.G, Color.B, Color.A };
						for (int32 k = 0; k < 4; ++k)
						{
							if (Defaults.IsValidIndex(Base + k) && !Filled[Base + k]) { Defaults[Base + k] = Comps[k]; Filled[Base + k] = true; }
						}
					}
				}
			};
			FillFromMaterial(EMaterialParameterType::Scalar);
			FillFromMaterial(EMaterialParameterType::Vector);

			// 감지 실패 시에도 대상 값만큼은 머티리얼 값으로
			if (!Filled[DataIndex] && !Target->bIsVector)
			{
				float Scalar = 0.f;
				if (SlotMaterial->GetScalarParameterValue(FHashedMaterialParameterInfo(Target->ParameterName), Scalar))
				{
					Defaults[DataIndex] = Scalar;
				}
			}

			Primitive->SetCustomPrimitiveDataFloatArray(0, Defaults);
		}

		const TArray<float>& Data = Primitive->GetCustomPrimitiveData().Data;
		FFakeLightCPDEntry& Entry = FakeLightCPDs.AddDefaulted_GetRef();
		Entry.Component = Primitive;
		Entry.DataIndex = DataIndex;
		Entry.OriginalValues.Append(&Data[DataIndex], NumFloats);
	};
	
	// MID 하나에 대해 대상 파라미터의 원래값을 저장
	auto TrackMID = [this](UMaterialInstanceDynamic* MID, const TArray<const FCPNightEmissiveTarget*>& Targets)
	{
		for (const FCPNightEmissiveTarget* Target : Targets)
		{
			const bool bAlreadyTracked = FakeLights.ContainsByPredicate([MID, Target](const FFakeLightEntry& Entry)
			{
				return Entry.MID.Get() == MID && Entry.ParameterName == Target->ParameterName;
			});
			if (bAlreadyTracked) continue;
			
			const FHashedMaterialParameterInfo ParamInfo(Target->ParameterName);
			FLinearColor OriginalValue = FLinearColor::Black;
			
			if (Target->bIsVector)
			{
				if (!MID->GetVectorParameterValue(ParamInfo, OriginalValue)) continue;
			}
			else
			{
				float Scalar = 0.f;
				if (!MID->GetScalarParameterValue(ParamInfo, Scalar)) continue;
				OriginalValue = FLinearColor(Scalar, 0.f, 0.f, 0.f);
			}
			
			FFakeLightEntry& Entry = FakeLights.AddDefaulted_GetRef();
			Entry.MID = MID;
			Entry.ParameterName = Target->ParameterName;
			Entry.bIsVector = Target->bIsVector;
			Entry.OriginalValue = OriginalValue;
		}
	};
	
	for (AActor* Actor : Actors)
	{
		if (!IsValid(Actor)) continue;
		
		TArray<UPrimitiveComponent*> Primitives;
		Actor->GetComponents<UPrimitiveComponent>(Primitives);
		
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			if (!Primitive) continue;
			
			const int32 NumMaterials = Primitive->GetNumMaterials();
			for (int32 Index = 0; Index < NumMaterials; ++Index)
			{
				UMaterialInterface* SlotMaterial = Primitive->GetMaterial(Index);
				if (!SlotMaterial) continue;
				
				const TArray<const FCPNightEmissiveTarget*>* AllTargets = TargetsByBase.Find(SlotMaterial->GetBaseMaterial());
				if (!AllTargets) continue;

				// Custom Primitive Data 대상은 컴포넌트 값으로, 나머지만 MID로 처리
				TArray<const FCPNightEmissiveTarget*> MIDTargets;
				for (const FCPNightEmissiveTarget* Target : *AllTargets)
				{
					const int32 CPDIndex = FindCPDIndex(SlotMaterial, Target);
					if (CPDIndex >= 0)
					{
						TrackCPD(Primitive, SlotMaterial, Target, CPDIndex);
					}
					else
					{
						MIDTargets.Add(Target);
					}
				}
				if (MIDTargets.IsEmpty()) continue;
				const TArray<const FCPNightEmissiveTarget*>* Targets = &MIDTargets;
				
				// 이미 MID인 슬롯(BP가 만든 것 포함)은 그대로 추적
				UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(SlotMaterial);
				if (!MID)
				{
					// 같은 원본 머티리얼은 MID 하나를 공유
					TObjectPtr<UMaterialInstanceDynamic>& Shared = SharedFakeLightMIDs.FindOrAdd(SlotMaterial);
					if (!Shared)
					{
						Shared = UMaterialInstanceDynamic::Create(SlotMaterial, this);
					}
					MID = Shared;
					if (!MID) continue;
					
					Primitive->SetMaterial(Index, MID);
				}
				
				TrackMID(MID, *Targets);
			}
		}
	}
	
	// 새로 들어온 라이트에도 현재 낮/밤 상태 즉시 반영
	if (FakeLights.Num() + FakeLightCPDs.Num() != PrevCount && LastFakeLightNightFactor >= 0.f)
	{
		UpdateFakeLights(LastFakeLightNightFactor, true);
	}
}

void ACPTimeOfDayController::HandleLevelAddedToWorld(ULevel* InLevel, UWorld* InWorld)
{
	if (!InLevel || InWorld != GetWorld()) return;

	CollectFakeLights(InLevel->Actors);
}

void ACPTimeOfDayController::UpdateFakeLights(float NightFactor, bool bForce)
{
	// 값 변화가 거의 없으면 매 틱 파라미터 갱신 생략
	if (!bForce && LastFakeLightNightFactor >= 0.f && FMath::IsNearlyEqual(NightFactor, LastFakeLightNightFactor, 0.001f))
	{
		return;
	}

	LastFakeLightNightFactor = NightFactor;

	for (int32 Index = FakeLights.Num() - 1; Index >= 0; --Index)
	{
		UMaterialInstanceDynamic* MID = FakeLights[Index].MID.Get();
		if (!MID)
		{
			FakeLights.RemoveAtSwap(Index);
			continue;
		}

		// 낮 = 0, 밤 = 원래값
		const FFakeLightEntry& Entry = FakeLights[Index];
		if (Entry.bIsVector)
		{
			MID->SetVectorParameterValue(Entry.ParameterName, Entry.OriginalValue * NightFactor);
		}
		else
		{
			MID->SetScalarParameterValue(Entry.ParameterName, Entry.OriginalValue.R * NightFactor);
		}
	}

	for (int32 Index = FakeLightCPDs.Num() - 1; Index >= 0; --Index)
	{
		const FFakeLightCPDEntry& Entry = FakeLightCPDs[Index];
		UPrimitiveComponent* Primitive = Entry.Component.Get();
		if (!Primitive)
		{
			FakeLightCPDs.RemoveAtSwap(Index);
			continue;
		}

		// 낮 = 0, 밤 = 원래값
		for (int32 Offset = 0; Offset < Entry.OriginalValues.Num(); ++Offset)
		{
			Primitive->SetCustomPrimitiveDataFloat(Entry.DataIndex + Offset, Entry.OriginalValues[Offset] * NightFactor);
		}
	}
}
