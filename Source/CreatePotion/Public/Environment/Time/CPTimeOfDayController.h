#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPTimeOfDayController.generated.h"

class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UVolumetricCloudComponent;
class UPostProcessComponent;
class UStaticMeshComponent;
class UCurveFloat;
class UMaterialInstanceDynamic;
class UNiagaraParameterCollection;
class UNiagaraParameterCollectionInstance;
class UCPTimeSubsystem;

// 시간에 따른 환경 변화 연출용 액터
UCLASS()
class CREATEPOTION_API ACPTimeOfDayController : public AActor
{
	GENERATED_BODY()

public:
	ACPTimeOfDayController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleTimeChanged(int64 NewMinutes);

	// 표시 시간을 목표 시간 쪽으로 보간
	void UpdateVisualTime();

	// 해·달 회전, 하늘 밝기, 스카이라이트, 반딧불이 값을 시간에 맞춰 적용
	void ApplyTimeOfDay(double GameMinutes);

private:
	// ---------- Components ----------
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDirectionalLightComponent> MoonLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UExponentialHeightFogComponent> HeightFog;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UVolumetricCloudComponent> VolumetricCloud;

	// 하늘 메시
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SkySphere;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPostProcessComponent> PostProcess;

	// ---------- Sun / Moon ----------
	// 태양 궤도 시작 각도
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Sun")
	float SunPitchOffset = -170.f;

	// 해·달 방향(Yaw)
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Sun")
	float SunYaw = 0.f;

	// ---------- Sky ----------
	// 시간(0~1)에 따른 스카이라이트 강도
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Sky")
	TObjectPtr<UCurveFloat> SkyLightIntensityCurve;

	// 하늘 메시 머티리얼의 밝기 파라미터 이름
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Sky")
	FName SkyIntensityParameterName = TEXT("SkyIntensity");

	// 태양 고도 Sin 값이 이 범위에서 하늘 밝기 0 → 1로 바뀜
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Sky")
	FVector2D SkyIntensitySunHeightRange = FVector2D(-0.1, 0.1);

	// ---------- Firefly ----------
	// 시간(0~1)에 따른 반딧불이 세기
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Firefly")
	TObjectPtr<UCurveFloat> FireflyCurve;

	// 환경 나이아가라 파라미터 컬렉션
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Firefly")
	TObjectPtr<UNiagaraParameterCollection> EnvironmentNiagaraParameter;

	// 컬렉션 안의 밤 정도 파라미터 이름
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Firefly")
	FName NightFactorParameterName = TEXT("NightFactor");

	// ---------- Visual Interpolation ----------
	// 표시 시간 갱신 주기(초)
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Interpolation", meta = (ClampMin = "0.001"))
	float VisualUpdateInterval = 0.01f;

	// 표시 시간 보간 속도
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Interpolation", meta = (ClampMin = "0.0"))
	float VisualInterpSpeed = 0.1f;

	// 이 값(분)보다 크게 시간이 바뀌면 보간 없이 바로 이동
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Interpolation", meta = (ClampMin = "0.0"))
	double SnapThresholdMinutes = 1.0;

	// ---------- Runtime ----------
	// 밤하늘 강도 조절용
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SkyMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraParameterCollectionInstance> EnvironmentNiagaraInstance;

	UPROPERTY(Transient)
	TObjectPtr<UCPTimeSubsystem> TimeSubsystem;

	// 화면에 표시된 현재 시간
	double VisualGameMinutes = 0.0;

	// 실제 게임 시간(목표 시간)
	double TargetGameMinutes = 0.0;

	FTimerHandle VisualUpdateTimerHandle;
};
