#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "Resource/CPResourceType.h"
#include "CPFieldBarrierActor.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// 장애물의 진행 단계
UENUM()
enum class ECPFieldBarrierState : uint8
{
	Closed,
	Opening,
	Open
};

// 정해진 포션을 맞으면 서서히 사라져 길을 여는 장애물. 얼음벽과 금 간 바위벽에 쓴다.
UCLASS()
class CREATEPOTION_API ACPFieldBarrierActor : public ACPBaseFieldActor
{
	GENERATED_BODY()

public:
	ACPFieldBarrierActor();

	virtual void Tick(float DeltaSeconds) override;

	// 닫혀 있고 OpenTags에 있는 포션일 때만 열리기 시작한다.
	virtual bool ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor = nullptr) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 처음 배치할 때 저장 키로 쓸 고유 Id를 만든다.
	virtual void PostActorCreated() override;

	// 복제한 액터가 원본과 같은 Id를 쓰지 않게 새로 만든다.
	virtual void PostEditImport() override;

	// 사라지기 시작할 때 부른다. 녹는 이펙트 같은 추가 연출을 Blueprint에서 붙인다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Barrier")
	void OnBarrierOpeningStarted(float Duration);

	// 완전히 열렸을 때 부른다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Barrier")
	void OnBarrierOpened();

	// 다시 막혔을 때 부른다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Barrier")
	void OnBarrierClosed();

private:
	// 게임 시간이 바뀔 때마다 다시 막을 시각이 됐는지 확인한다.
	UFUNCTION()
	void HandleTimeChanged(int64 Time);

	// 사라지는 연출을 끝내고 열린 상태로 바꾼 뒤 다시 막힐 시각을 기록한다.
	void FinishOpening();

	// 연출 없이 바로 닫힌 상태로 만든다.
	void SetClosedImmediately();

	// 연출 없이 바로 열린 상태로 만든다.
	void SetOpenImmediately();

	// 장애물 자리에 캐릭터가 겹쳐 있는지 확인한다.
	bool IsPawnInsideBarrier() const;

	// 메시마다 Dissolve 값을 바꿀 머티리얼 인스턴스를 만든다.
	void CreateDissolveMaterials();

	// 모든 머티리얼 인스턴스에 Dissolve 값을 넣는다.
	void SetDissolve(float Value);

	// 상태 서브시스템에서 이 장애물을 가리키는 키를 만든다.
	FCPResourceNodeKey MakeStateKey() const;

protected:
	// 길을 막는 기본 메시
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Barrier")
	TObjectPtr<UStaticMeshComponent> BarrierMesh;

	// 이 장애물을 여는 포션 효과 태그
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Barrier", meta = (Categories = "Potion.Effect"))
	FGameplayTagContainer OpenTags;

	// 포션을 맞은 뒤 완전히 사라질 때까지 걸리는 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrier", meta = (ClampMin = "0.0", Units = "s"))
	float OpenDuration = 5.f;

	// 열린 뒤 다시 막히는지 여부. 한 번 열면 끝인 관문은 끈다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrier")
	bool bRespawns = true;

	// 열린 뒤 다시 막힐 때까지의 게임 시간(분)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrier", meta = (EditCondition = "bRespawns", ClampMin = "1"))
	int32 RespawnMinutes = 60;

	// 열린 상태를 저장해 레벨을 다시 들어오거나 불러와도 유지할지 여부. 끄면 다시 들어올 때 막힌 채로 시작한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Barrier")
	bool bSaveOpenState = false;

	// 사라지는 정도를 받는 머티리얼 스칼라 파라미터 이름
	UPROPERTY(EditDefaultsOnly, Category = "Barrier")
	FName DissolveParameterName = TEXT("Dissolve");

	// 저장 키로 쓰는 장애물 고유 Id
	UPROPERTY(VisibleAnywhere, Category = "Barrier")
	FGuid BarrierId;

private:
	// 사라지는 연출에 쓰는 머티리얼 인스턴스
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DissolveMaterials;

	// 현재 진행 단계
	ECPFieldBarrierState State = ECPFieldBarrierState::Closed;

	// 사라지기 시작한 뒤 지난 시간
	float OpenElapsed = 0.f;

	// 다시 막힐 게임 시각(분). 다시 막히지 않으면 MAX_int64
	int64 CloseAtMinutes = MAX_int64;
};
