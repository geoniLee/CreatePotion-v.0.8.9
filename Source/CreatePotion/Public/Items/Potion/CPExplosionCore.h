#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "CPExplosionCore.generated.h"

class ACPBaseFieldActor;
struct FGameplayEventData;

// 폭발 포션이 깨진 자리에서 모임 → 폭발 순서를 진행하는 액터. 이펙트를 재생하고 폭발 순간에 필드 액터에 알린다.
// 폭발의 시간과 중심 높이는 이 클래스 한 곳에만 두고, 캐릭터 폭발 GA가 여기서 받아 쓴다.
UCLASS()
class CREATEPOTION_API ACPExplosionCore : public AActor
{
	GENERATED_BODY()

public:
	ACPExplosionCore();

	// 포션 효과 이벤트에 실려 온 폭발 진행 액터를 돌려준다. 실려 있지 않으면 같은 기본값을 쓰도록 클래스 기본 객체를 돌려준다.
	static const ACPExplosionCore* ResolveFromEvent(const FGameplayEventData* EventData);

	// 폭발 순서를 시작한다. 포션 충돌 처리에서 대상 전달이 끝난 뒤 한 번 부른다.
	void StartExplosion(const TArray<ACPBaseFieldActor*>& InFieldTargets);

	// 충돌 뒤 끌어당김이 시작될 때까지의 시간을 돌려준다.
	float GetPullDelay() const { return PullDelay; }

	// 끌어당김이 시작된 뒤 폭발까지의 시간을 돌려준다.
	float GetPullDuration() const { return PullDuration; }

	// 충돌 지점에서 폭발 중심까지 올리는 높이를 돌려준다.
	float GetCenterZOffset() const { return CenterZOffset; }

private:
	// 끌어당김이 시작되는 시각에 모이는 이펙트를 재생한다.
	void HandleGather();

	// 폭발 이펙트를 재생하고 필드 액터에 Explosion을 전달한 뒤 사라진다.
	void HandleBlast();

	// 폭발 중심에서 게임플레이 큐를 한 번 실행한다.
	void ExecuteCueAtCenter(const FGameplayTag& CueTag);

protected:
	// 충돌 뒤 끌어당김이 시작될 때까지의 시간
	UPROPERTY(EditDefaultsOnly, Category = "Explosion", meta = (ClampMin = "0.0", Units = "s"))
	float PullDelay = 0.5f;

	// 끌어당김이 시작된 뒤 폭발까지의 시간
	UPROPERTY(EditDefaultsOnly, Category = "Explosion", meta = (ClampMin = "0.05", Units = "s"))
	float PullDuration = 2.3f;

	// 충돌 지점에서 폭발 중심까지 올리는 높이
	UPROPERTY(EditDefaultsOnly, Category = "Explosion", meta = (Units = "cm"))
	float CenterZOffset = 100.f;

	// 모이는 이펙트의 게임플레이 큐 태그
	UPROPERTY(EditDefaultsOnly, Category = "Explosion", meta = (Categories = "GameplayCue"))
	FGameplayTag GatherCueTag;

	// 폭발 이펙트의 게임플레이 큐 태그
	UPROPERTY(EditDefaultsOnly, Category = "Explosion", meta = (Categories = "GameplayCue"))
	FGameplayTag ExplodeCueTag;

private:
	// 폭발 순간에 Explosion을 전달할 필드 액터
	TArray<TWeakObjectPtr<ACPBaseFieldActor>> FieldTargets;

	// 모이는 이펙트 타이머
	FTimerHandle GatherTimerHandle;

	// 폭발 타이머
	FTimerHandle BlastTimerHandle;
};
