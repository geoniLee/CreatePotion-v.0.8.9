// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "CPLevelTravelSubsystem.generated.h"

/**
 * 
 */
class UWorld;
class UGameplayAbility;
class ULocalPlayer;
class APawn;
struct FWorldContext;

UCLASS()
class CREATEPOTION_API UCPLevelTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static TOptional<FTimerHandle> FindPotionDurationTimer(const UGameplayAbility& Ability);
	static TOptional<float> FindRestoredPotionDuration(const UGameplayAbility& Ability);

	UFUNCTION(BlueprintCallable, Category = "Level Travel")
	void TravelToLevel(TSoftObjectPtr<UWorld> TargetLevel, FName DestinationSpawnPointId);

	UFUNCTION(BlueprintPure, Category = "Level Travel")
	FName GetPendingSpawnPointId() const;
	
	void ConsumePendingSpawnPointId();

	UPROPERTY(BlueprintReadOnly, Category = "Level Travel")
	FName PreviousLevelName = NAME_None;
	
private:
	struct FPotionEffectSnapshot
	{
		TSubclassOf<UGameplayAbility> AbilityClass;
		float RemainingSeconds;
		float ElapsedSeconds;
	};

	void CapturePlayerPotionEffects(const FWorldContext& WorldContext, const FString& MapName);
	void RestorePlayerPotionEffects(UWorld* World);

	TMap<TWeakObjectPtr<ULocalPlayer>, TArray<FPotionEffectSnapshot>> PendingPlayerPotionEffects;
	TWeakObjectPtr<APawn> RestoringPawn;
	const FPotionEffectSnapshot* RestoringPotionEffect = nullptr;

	UPROPERTY()
	FName PendingSpawnPointId = NAME_None;

};
