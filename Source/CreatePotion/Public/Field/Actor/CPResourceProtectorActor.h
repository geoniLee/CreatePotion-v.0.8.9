#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "GameCore/Interface/CPPoolable.h"
#include "Resource/CPResourceType.h"
#include "CPResourceProtectorActor.generated.h"

class UMaterialInterface;
class USphereComponent;

// 스포너가 채집물 자리에 겹쳐 놓아 채집을 막는 보호 액터. 정해진 포션을 맞으면 사라지고 채집물이 풀린다. 벌레 떼와 시든 채집물에 쓴다.
UCLASS()
class CREATEPOTION_API ACPResourceProtectorActor : public ACPBaseFieldActor, public ICPPoolable
{
	GENERATED_BODY()

public:
	ACPResourceProtectorActor();

	// 스포너가 보호할 채집 포인트와 그 자리의 채집물 액터를 넘긴다. 채집물 초기화가 끝난 뒤에 부른다.
	void InitializeProtector(const FCPResourceNodeKey& InNodeKey, AActor* InProtectedNode);

	// 보호 중이고 UnlockTags에 있는 포션일 때만 풀린다.
	virtual bool ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor = nullptr) override;

	virtual void OnAcquireFromPool_Implementation() override;

	// 채집물의 머티리얼을 되돌리고 보호 대상 정보를 비운다.
	virtual void OnReleaseToPool_Implementation() override;

protected:
	// 포션으로 풀린 순간 부른다. 액터가 사라진 뒤에도 남을 연출(흩어지는 이펙트 등)을 Blueprint에서 만든다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Protector")
	void OnProtectorUnlocked();

private:
	// 채집물 메시에 보호 중 머티리얼을 씌우거나 원래 머티리얼로 되돌린다.
	void ApplyNodeMaterial(bool bProtecting);

	// 이 액터를 풀로 돌려보낸다.
	void ReturnToPool();

protected:
	// 포션의 효과 범위 검사에 이 액터가 잡히게 하는 구. 캐릭터와 포션은 막지 않는다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Protector")
	TObjectPtr<USphereComponent> PotionArea;

	// 이 보호를 푸는 포션 효과 태그
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Protector", meta = (Categories = "Potion.Effect"))
	FGameplayTagContainer UnlockTags;

	// 보호하는 동안 채집물 메시에 덮어씌울 머티리얼. 비우면 채집물을 그대로 둔다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Protector")
	TObjectPtr<UMaterialInterface> ProtectedNodeMaterial;

private:
	// 보호 중인 채집 포인트. 풀에 있는 동안은 비어 있다.
	FCPResourceNodeKey NodeKey;

	// 보호 중인 채집물 액터
	TWeakObjectPtr<AActor> ProtectedNode;
};
