#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "CPFieldStatePassageActor.generated.h"

class ACharacter;
class UBoxComponent;
class UPrimitiveComponent;
class UStaticMeshComponent;

// 정해진 상태 태그를 가진 캐릭터만 지나갈 수 있는 통로. 그 캐릭터의 이동에서만 이 액터의 막는 충돌을 빼 준다. 점액 굴에 쓴다.
UCLASS()
class CREATEPOTION_API ACPFieldStatePassageActor : public AActor
{
	GENERATED_BODY()

public:
	ACPFieldStatePassageActor();

protected:
	virtual void BeginPlay() override;

	// 통과를 허락했던 캐릭터 모두에게서 충돌 무시를 되돌린다.
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 캐릭터가 통과를 허락받거나 통로를 벗어나 허락이 풀렸을 때 부른다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Passage")
	void OnPassageAllowedChanged(ACharacter* Character, bool bAllowed);

private:
	// 캐릭터가 판정 영역에 들어왔을 때 통과 허락을 다시 본다.
	UFUNCTION()
	void HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// 캐릭터가 판정 영역에서 나갔을 때 통과 허락을 다시 본다.
	UFUNCTION()
	void HandleTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// 판정 영역 안의 캐릭터를 보고 통과 허락을 주거나 거둔다. 영역 안에 캐릭터가 있는 동안 주기적으로 다시 부른다.
	void RefreshPassage();

	// 캐릭터의 이동에서 이 통로의 막는 충돌을 빼거나 되돌린다.
	void SetCharacterIgnoresBlockers(ACharacter* Character, bool bIgnore) const;

	// 이 액터에서 캐릭터를 막는 충돌 컴포넌트를 모은다.
	void CacheBlockingComponents();

protected:
	// 루트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Passage")
	TObjectPtr<USceneComponent> Root;

	// 통로를 막는 메시(굴의 지붕). 허락받은 캐릭터만 이 충돌을 지나간다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Passage")
	TObjectPtr<UStaticMeshComponent> BlockerMesh;

	// 통로와 양쪽 입구를 덮는 판정 영역. 이 안에 있는 동안 통과 허락이 유지된다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Passage")
	TObjectPtr<UBoxComponent> PassTrigger;

	// 지나가려면 캐릭터가 갖고 있어야 하는 상태 태그. 비워 두면 아무도 지나가지 못한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Passage")
	FGameplayTag RequiredStateTag;

	// 영역 안에 선 채로 상태가 바뀌는 것을 확인하는 주기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Passage", meta = (ClampMin = "0.05", Units = "s"))
	float RecheckInterval = 0.2f;

private:
	// 캐릭터를 막는 충돌 컴포넌트
	TArray<TWeakObjectPtr<UPrimitiveComponent>> BlockingComponents;

	// 지금 통과를 허락받은 캐릭터
	TArray<TWeakObjectPtr<ACharacter>> AllowedCharacters;

	// 영역 안에 캐릭터가 있는 동안 도는 확인 타이머
	FTimerHandle RecheckTimerHandle;
};
