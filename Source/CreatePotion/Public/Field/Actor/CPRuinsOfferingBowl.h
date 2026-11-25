#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Resource/CPResourceType.h"
#include "CPRuinsOfferingBowl.generated.h"

class UBoxComponent;
class UCPForageableItemData;
class UCPRuinsOfferingComponent;
class UPointLightComponent;

// 유적 제단의 봉헌 그릇. 정해진 재료를 상호작용으로 한 번 받고 채워진 상태를 저장한다.
UCLASS()
class CREATEPOTION_API ACPRuinsOfferingBowl : public AActor
{
	GENERATED_BODY()

public:
	ACPRuinsOfferingBowl();

	// 그릇이 이번 실행에서 처음 채워졌을 때 알린다.
	FSimpleMulticastDelegate OnFilled;

	// 채워져 있는지 반환한다.
	bool IsFilled() const { return bFilled; }

	// 상호작용한 캐릭터의 인벤토리에서 요구 재료 1개를 빼고 그릇을 채운다.
	bool TryOffer(AActor* Interactor);

protected:
	virtual void BeginPlay() override;

	// 처음 배치할 때 저장 키로 쓸 고유 Id를 만든다.
	virtual void PostActorCreated() override;

	// 복제한 액터가 원본과 같은 Id를 쓰지 않게 새로 만든다.
	virtual void PostEditImport() override;

private:
	// 채움 상태와 빛 표시를 맞춘다.
	void SetFilled(bool bInFilled);

	// 상태 서브시스템에서 이 그릇을 가리키는 키를 만든다.
	FCPResourceNodeKey MakeStateKey() const;

	// 상호작용 탐색에 걸리는 쿼리 전용 영역. 그릇 메시 위에 겹쳐 둔다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Offering")
	TObjectPtr<UBoxComponent> InteractionVolume;

	// 상호작용을 받아 이 액터에 넘긴다.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Offering")
	TObjectPtr<UCPRuinsOfferingComponent> OfferingInteractable;

	// 채워졌을 때 켜지는 빛.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Offering")
	TObjectPtr<UPointLightComponent> FilledLight;

	// 이 그릇이 받는 재료.
	UPROPERTY(EditInstanceOnly, Category = "Ruins|Offering")
	TObjectPtr<UCPForageableItemData> RequiredItem;

	// 저장 키로 쓰는 그릇 고유 Id.
	UPROPERTY(VisibleAnywhere, Category = "Ruins|Offering")
	FGuid BowlId;

	// 이번 실행에서 채워져 있는지 여부.
	bool bFilled = false;
};
