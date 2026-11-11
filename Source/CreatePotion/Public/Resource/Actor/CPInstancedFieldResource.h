#pragma once

#include "CoreMinimal.h"
#include "EngineUtils.h"
#include "Field/Actor/CPNestActor.h"
#include "PCGComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Resource/CPResourceType.h"
#include "CPInstancedFieldResource.generated.h"

class ACPResourceNodeActor;
class UCPResourceDefinition;

// ISM 인스턴스 하나에 대응하는 채집 슬롯
struct FCPInstancedResourceSlot
{
	// 인스턴스가 속한 ISM 컴포넌트
	TWeakObjectPtr<UInstancedStaticMeshComponent> Component;

	// 컴포넌트 안에서의 인스턴스 번호
	int32 InstanceIndex = INDEX_NONE;

	// PCG가 배치한 원래 월드 트랜스폼
	FTransform WorldTransform;

	// 이 인스턴스에 적용할 채집물 정의
	TWeakObjectPtr<UCPResourceDefinition> Definition;

	// 상태 서브시스템에 기록되는 식별 키
	FCPResourceNodeKey Key;

	// 현재 인스턴스를 대신하고 있는 풀 액터
	TWeakObjectPtr<ACPResourceNodeActor> ActiveActor;
	
	// 고갈된 동안 이 자리에 다른 채집물이 스폰되지 않게 막는 숨김 충돌체
	TWeakObjectPtr<UStaticMeshComponent> SpawnBlocker;

	// 채집되어 리스폰을 기다리는 중인지
	bool bDepleted = false;
};

UCLASS()
class CREATEPOTION_API ACPInstancedFieldResource : public AActor
{
	GENERATED_BODY()
	
public:
	ACPInstancedFieldResource();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostActorCreated() override;
	virtual void PostEditImport() override;

private:
	// 채집 완료 이벤트를 받아 해당 슬롯을 고갈로 표시
	void HandleNodeHarvested(const FCPResourceNodeKey& Key);

	// 게임 시간이 바뀔 때 리스폰 시각이 지난 슬롯을 복원
	UFUNCTION()
	void HandleTimeChanged(int64 Time);

	// 소스 액터의 ISM 인스턴스로 슬롯 목록을 구성
	void BuildSlots();

	// 플레이어 거리 기준으로 슬롯을 치환하거나 복원
	void UpdateProxies();

	// 인스턴스를 숨기고 풀 액터를 배치
	void ActivateSlot(FCPInstancedResourceSlot& Slot);

	// 풀 액터를 반납하고 인스턴스를 되살림
	void DeactivateSlot(FCPInstancedResourceSlot& Slot);

	// ISM 인스턴스를 스케일 0으로 숨기거나 원래 트랜스폼으로 복원
	void SetInstanceHidden(const FCPInstancedResourceSlot& Slot, bool bHidden) const;
	
	// 고갈된 자리의 스폰 차단 충돌체를 만들거나 제거
	void SetSpawnBlocker(FCPInstancedResourceSlot& Slot, bool bEnabled);
	
	// 리스폰 자리에 Pawn이 있어 복원을 미뤄야 하는지
	bool IsRespawnBlocked(const FCPInstancedResourceSlot& Slot) const;
	
	// 슬롯의 나무에 놓인 알을 제거
	void RemoveNestsOnSlot(const FCPInstancedResourceSlot& Slot);

	// 둥지 PCG 생성이 끝났을 때 고갈된 나무의 알을 제거
	void HandleNestsGenerated(UPCGComponent* GeneratedComponent);

	// 인스턴스 위치를 격자로 양자화해 슬롯 번호로 변환
	int32 MakeSlotIndex(const FVector& Location) const;

	// 현재 필드가 속한 레벨 Id
	FName GetLevelId() const;

private:
	// 레벨 배치용 루트
	UPROPERTY(VisibleAnywhere, Category = "Component")
	TObjectPtr<USceneComponent> SceneRoot;

	// ISM을 가진 소스 액터(PCG 볼륨)
	UPROPERTY(EditInstanceOnly, Category = "Resource")
	TArray<TObjectPtr<AActor>> SourceActors;

	// ISM 메시별 채집물 정의. 여기에 없는 메시는 장식으로 남김
	UPROPERTY(EditAnywhere, Category = "Resource")
	TMap<TObjectPtr<UStaticMesh>, TObjectPtr<UCPResourceDefinition>> DefinitionByMesh;

	// 치환에 사용할 채집물 액터 클래스
	UPROPERTY(EditAnywhere, Category = "Resource")
	TSubclassOf<ACPResourceNodeActor> ResourceNodeActorClass;

	// 이 거리 안의 인스턴스를 액터로 치환
	UPROPERTY(EditAnywhere, Category = "Resource", meta = (ClampMin = "0"))
	float ActivationRadius = 1500.f;

	// 이 거리 밖의 액터를 인스턴스로 복원
	UPROPERTY(EditAnywhere, Category = "Resource", meta = (ClampMin = "0"))
	float DeactivationRadius = 2000.f;

	// 거리 검사 주기(초)
	UPROPERTY(EditAnywhere, Category = "Resource", meta = (ClampMin = "0.05"))
	float UpdateInterval = 0.25f;

	// 슬롯 번호 계산에 쓰는 위치 격자 크기
	UPROPERTY(EditAnywhere, Category = "Resource", meta = (ClampMin = "1"))
	float KeyGridSize = 50.f;
	
	// 리스폰 검사 시 메시 경계에 더하는 여유 거리
	UPROPERTY(EditAnywhere, Category = "Resource", meta = (ClampMin = "0"))
	float RespawnClearance = 100.f;
	
	// 알을 배치하는 PCG 볼륨(Nest 볼륨). 생성 완료 시점을 받기 위해 지정
	UPROPERTY(EditInstanceOnly, Category = "Resource|Nest")
	TArray<TObjectPtr<AActor>> NestSourceActors;

	// 알이 놓이는 나무 메시. 여기에 있는 메시의 슬롯만 알 제거 대상
	UPROPERTY(EditAnywhere, Category = "Resource|Nest")
	TSet<TObjectPtr<UStaticMesh>> NestHostMeshes;

	// 나무 원점에서 이 수평 거리 안의 알을 그 나무의 알로 판정(cm)
	UPROPERTY(EditAnywhere, Category = "Resource|Nest", meta = (ClampMin = "0"))
	float NestLinkRadius = 300.f;

	// 상태 키의 SpawnerId로 쓰는 필드 고유 Id
	UPROPERTY(VisibleAnywhere, Category = "Resource")
	FGuid FieldId;

	// 전체 슬롯
	TArray<FCPInstancedResourceSlot> Slots;

	// 키의 SlotIndex에서 Slots 배열 번호 찾기
	TMap<int32, int32> SlotArrayIndexByKeyIndex;

	// 리스폰 대기 중인 Slots 배열 번호
	TSet<int32> DepletedSlots;

	// 거리 검사 타이머
	FTimerHandle UpdateTimerHandle;
};

inline void ACPInstancedFieldResource::RemoveNestsOnSlot(const FCPInstancedResourceSlot& Slot)
{
	const UInstancedStaticMeshComponent* Component = Slot.Component.Get();
	UStaticMesh* MeshAsset = Component ? Component->GetStaticMesh() : nullptr;
	if (!MeshAsset || !NestHostMeshes.Contains(MeshAsset)) return;

	const FVector TreeLocation = Slot.WorldTransform.GetLocation();
	const float LinkRadiusSq = FMath::Square(NestLinkRadius);

	for (TActorIterator<ACPNestActor> It(GetWorld()); It; ++It)
	{
		ACPNestActor* Nest = *It;
		if (!IsValid(Nest) || Nest->IsActorBeingDestroyed()) continue;

		if (FVector::DistSquaredXY(Nest->GetActorLocation(), TreeLocation) <= LinkRadiusSq)
		{
			Nest->Destroy();
		}
	}
}

inline void ACPInstancedFieldResource::HandleNestsGenerated(UPCGComponent* GeneratedComponent)
{
	for (const int32 ArrayIndex : DepletedSlots)
	{
		RemoveNestsOnSlot(Slots[ArrayIndex]);
	}
}
