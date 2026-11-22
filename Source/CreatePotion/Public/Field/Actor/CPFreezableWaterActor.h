#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "CPFreezableWaterActor.generated.h"

class UBoxComponent;

// 수면 높이에 놓는 판. 던진 포션을 수면에서 터지게 하고, 정해진 포션이 떨어진 자리에 얼음 발판을 만든다.
UCLASS()
class CREATEPOTION_API ACPFreezableWaterActor : public ACPBaseFieldActor
{
	GENERATED_BODY()

public:
	ACPFreezableWaterActor();

	// FreezeTags의 포션이 수면 위에 떨어졌을 때 그 자리에 얼음 발판을 만든다.
	virtual bool ExecutePotionReactionAt(const FGameplayTag& EventTag, AActor* InstigatorActor, const FVector& ImpactPoint) override;

protected:
	// 얼음 발판이 생긴 직후 부른다. 어는 이펙트 같은 추가 연출을 Blueprint에서 붙인다.
	UFUNCTION(BlueprintImplementableEvent, Category = "FreezableWater")
	void OnIcePlatformSpawned(AActor* IcePlatform);

protected:
	// 수면을 덮는 얇은 판. 던진 포션만 막는다. 윗면이 얼음 발판이 놓이는 높이다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FreezableWater")
	TObjectPtr<UBoxComponent> SurfaceBox;

	// 수면을 얼리는 포션 효과 태그
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FreezableWater", meta = (Categories = "Potion.Effect"))
	FGameplayTagContainer FreezeTags;

	// 포션이 떨어진 자리에 만들 얼음 발판 액터 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FreezableWater")
	TSubclassOf<AActor> IcePlatformClass;

	// 얼음 발판이 유지되는 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FreezableWater", meta = (ClampMin = "0.0", Units = "s"))
	float IceDuration = 10.f;

	// 충돌 위치가 판 윗면에서 이 높이 안에 있어야 수면에 떨어진 것으로 본다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FreezableWater", meta = (ClampMin = "0.0", Units = "cm"))
	float ImpactHeightTolerance = 100.f;
};
