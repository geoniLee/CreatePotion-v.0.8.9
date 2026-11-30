#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPTimeOfDayController.generated.h"

class UNiagaraParameterCollectionInstance;
class UNiagaraParameterCollection;
class UPostProcessComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UVolumetricCloudComponent;
class ADirectionalLight;
class UCPTimeSubsystem;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class ULevel;

// 낮에는 꺼지고 밤에만 켜지는 발광 머티리얼 대상
USTRUCT(BlueprintType)
struct FCPNightEmissiveTarget
{
	GENERATED_BODY()

	// 이 머티리얼을 부모(베이스)로 쓰는 모든 슬롯이 대상
	UPROPERTY(EditAnywhere)
	TObjectPtr<UMaterialInterface> BaseMaterial;

	// 낮에 0으로 내릴 파라미터 이름
	UPROPERTY(EditAnywhere)
	FName ParameterName;

	// true = 벡터(색) 파라미터, false = 스칼라 파라미터
	UPROPERTY(EditAnywhere)
	bool bIsVector = false;

	// 파라미터가 Custom Primitive Data로 연결된 경우 그 인덱스 (-1 = 머티리얼에서 자동 감지)
	UPROPERTY(EditAnywhere)
	int32 CustomPrimitiveDataIndex = -1;
};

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
	
	void UpdateSunRotation(double GameMinutes);
	
	void UpdateVisualTime();

	// 가짜라이트 머티리얼을 쓰는 컴포넌트를 찾아 MID로 교체 후 원래 발광값 저장
	void CollectFakeLights(const TArray<AActor*>& Actors);

	void HandleLevelAddedToWorld(ULevel* InLevel, UWorld* InWorld);

	// NightFactor(0=낮, 1=밤)에 맞춰 가짜라이트 발광값 적용
	void UpdateFakeLights(float NightFactor, bool bForce = false);

private:
	// Root Component
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;
	
	// Sun Light
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UDirectionalLightComponent> SunLight;
	
	// Moon Light
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UDirectionalLightComponent> MoonLight;
	
	// Sky Light
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<USkyLightComponent> SkyLight;
	
	// Sky Atmosphere
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere;
	
	// Height Fog
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UExponentialHeightFogComponent> HeightFog;
	
	// Volumetric Cloud
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UVolumetricCloudComponent> VolumetricCloud;
	
	// 하늘 메시
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UStaticMeshComponent> SkySphere;
	
	// 포스트 프로세스
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UPostProcessComponent> PostProcess;
	
	// Sky Light Intensity Curve
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UCurveFloat> SkyLightIntensityCurve;
	
	// 태양 궤도 시작 각도
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	float SunPitchOffset = -170.f;
	
	// 방향 조절용
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	float SunYaw = 0.f;
	
	// 반딧불이 커브
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UCurveFloat> FireflyCurve;
	
	// 나이아가라 파라미터
	UPROPERTY(EditAnywhere, Category = "Time Of Day")
	TObjectPtr<UNiagaraParameterCollection> EnvironmentNiagaraParameter;
	
	// 마을 가짜라이트·집 발광 머티리얼 (낮 = 0, 밤 = 원래값)
	UPROPERTY(EditAnywhere, Category = "Time Of Day|Fake Light")
	TArray<FCPNightEmissiveTarget> NightEmissiveTargets;
	
	struct FFakeLightEntry
	{
		TWeakObjectPtr<UMaterialInstanceDynamic> MID;
		FName ParameterName;
		bool bIsVector = false;
		FLinearColor OriginalValue = FLinearColor::Black;
	};
	
	TArray<FFakeLightEntry> FakeLights;

	// Custom Primitive Data로 발광값을 받는 컴포넌트 (예: FLight의 Powar = 5번)
	struct FFakeLightCPDEntry
	{
		TWeakObjectPtr<UPrimitiveComponent> Component;
		int32 DataIndex = INDEX_NONE;
		TArray<float> OriginalValues;
	};

	TArray<FFakeLightCPDEntry> FakeLightCPDs;
	
	// 원본 머티리얼 → 공유 MID (같은 머티리얼 슬롯은 MID 하나를 같이 써서 배칭 유지)
	UPROPERTY(Transient)
	TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInstanceDynamic>> SharedFakeLightMIDs;

	float LastFakeLightNightFactor = -1.f;

	FDelegateHandle LevelAddedHandle;

	// 밤하늘 강도 조절용
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;
	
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
