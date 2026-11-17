#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPSteamCloud.generated.h"

UCLASS()
class CREATEPOTION_API ACPSteamCloud : public AActor
{
	GENERATED_BODY()

public:
	ACPSteamCloud();
	static bool ObscuresSight(UWorld* World, const FVector& From, const FVector& To);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<class USphereComponent> SightVolume;

	UPROPERTY(VisibleAnywhere, Category = "Steam")
	TObjectPtr<class UStaticMeshComponent> DensityVolume;

	UPROPERTY(EditDefaultsOnly, Category = "Steam", meta = (ClampMin = "1", Units = "cm"))
	float Radius = 220.f;
};
