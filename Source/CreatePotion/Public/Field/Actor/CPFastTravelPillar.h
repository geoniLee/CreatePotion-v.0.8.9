#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPFastTravelPillar.generated.h"

class UBoxComponent;
class UCPFastTravelPillarComponent;
class UCPFastTravelSubsystem;
class UMaterialInstanceDynamic;
class UNiagaraSystem;
class UPointLightComponent;
class URotatingMovementComponent;
class UStaticMeshComponent;

// 빠른 이동 기둥. 상호작용하면 AreaId 지역이 빠른 이동 맵에 열리고, 해금 상태는 세이브에 남는다.
// AreaId는 DA_FastTravelAreas(CPDTSettings의 FastTravelAreaData)에 있는 지역 중에서 고른다.
UCLASS()
class CREATEPOTION_API ACPFastTravelPillar : public AActor
{
	GENERATED_BODY()

public:
	ACPFastTravelPillar();

	// 이 기둥의 지역이 해금되어 있는지 반환한다.
	bool IsActivated() const { return bActivated; }

	// 지역을 해금하고 기둥을 켠다. 새로 해금했을 때만 true.
	bool Activate();

	FName GetAreaId() const { return AreaId; }

	// 빠른 이동 도착 위치 (기둥 기준 ArrivalOffset)
	FVector GetArrivalLocation() const;

	// 도착 후 기둥을 바라보는 방향
	float GetArrivalYaw() const;

	// 이 기둥의 레벨·위치를 지역 데이터에 기록한다 (이동/AreaId 변경 시 자동). 기록 후 DA_FastTravelAreas를 저장해야 한다
	UFUNCTION(CallInEditor, Category = "FastTravel|Pillar")
	void SyncToAreaData();

protected:
	virtual void BeginPlay() override;

#if WITH_EDITOR
	virtual void PostEditMove(bool bFinished) override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	// 켜진 상태에 빛 표시를 맞춘다.
	void SetActivated(bool bInActivated);

	// 발광 슬롯의 동적 머티리얼을 만들고 켜진 색을 기억한다.
	void CacheGlowMaterials();

	// 게임 인스턴스의 빠른 이동 서브시스템을 찾는다.
	UCPFastTravelSubsystem* GetFastTravelSubsystem() const;

	// AreaId 드롭다운 목록 (지역 데이터의 AreaId들)
	UFUNCTION()
	TArray<FString> GetAreaIdOptions() const;

	// 지역 데이터의 표시 이름. 데이터에 없으면 AreaId를 그대로 쓴다.
	FText GetAreaDisplayName() const;

	// 상호작용 탐색에 걸리는 쿼리 전용 영역. 기둥 메시를 감싸 둔다.
	UPROPERTY(VisibleAnywhere, Category = "FastTravel|Pillar")
	TObjectPtr<UBoxComponent> InteractionVolume;

	// 상호작용을 받아 이 액터에 넘긴다.
	UPROPERTY(VisibleAnywhere, Category = "FastTravel|Pillar")
	TObjectPtr<UCPFastTravelPillarComponent> PillarInteractable;

	// 기둥 메시. 기본은 엔진 원기둥이며 BP나 배치한 기둥에서 바꾼다.
	UPROPERTY(VisibleAnywhere, Category = "FastTravel|Pillar")
	TObjectPtr<UStaticMeshComponent> PillarMesh;

	// 해금되었을 때 켜지는 빛.
	UPROPERTY(VisibleAnywhere, Category = "FastTravel|Pillar")
	TObjectPtr<UPointLightComponent> ActiveLight;

	// 해금된 기둥의 크리스탈을 돌린다. 대상은 CrystalComponentName 컴포넌트.
	UPROPERTY(VisibleAnywhere, Category = "FastTravel|Pillar")
	TObjectPtr<URotatingMovementComponent> CrystalSpin;

	// 회전시킬 크리스탈 메시 컴포넌트 이름 (BP에서 추가한 컴포넌트)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Pillar")
	FName CrystalComponentName = TEXT("CrystalMesh");

	// 해금 순간 기둥 바닥에서 재생할 이펙트
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Pillar")
	TObjectPtr<UNiagaraSystem> UnlockEffect;

	// 해금 여부에 따라 밝기를 바꿀 머티리얼 슬롯 이름 (문양·크리스탈)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Pillar")
	TArray<FName> GlowMaterialSlots;

	// 발광 색 파라미터 이름
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Pillar")
	FName GlowColorParameter = TEXT("Emission Color");

	// 해금 전 발광 배율 (0이면 완전히 꺼짐)
	UPROPERTY(EditDefaultsOnly, Category = "FastTravel|Pillar", meta = (ClampMin = "0", ClampMax = "1"))
	float LockedGlowScale = 0.05f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> GlowMaterials;

	// GlowMaterials와 같은 순서의 켜진 발광 색
	TArray<FLinearColor> GlowLitColors;

	// 해금할 지역 ID (DA_FastTravelAreas의 지역 중에서 선택)
	UPROPERTY(EditInstanceOnly, Category = "FastTravel|Pillar", meta = (GetOptions = "GetAreaIdOptions"))
	FName AreaId = NAME_None;

	// 도착 위치 (기둥 기준 로컬). 뷰포트에서 다이아몬드를 끌어 조정
	UPROPERTY(EditInstanceOnly, Category = "FastTravel|Pillar", meta = (MakeEditWidget))
	FVector ArrivalOffset = FVector(250.f, 0.f, 0.f);

	// 이 지역이 해금되어 있는지 여부.
	bool bActivated = false;
};
