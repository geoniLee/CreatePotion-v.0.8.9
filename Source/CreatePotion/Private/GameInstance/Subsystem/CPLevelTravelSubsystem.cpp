// Fill out your copyright notice in the Description page of Project Settings.


#include "GameInstance/Subsystem/CPLevelTravelSubsystem.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Character/GAS/Abilities/CPGA_PlayerEnemyGust.h"
#include "Character/GAS/Abilities/CPGA_PlayerEnemyStench.h"
#include "Character/GAS/Abilities/CPGA_PlayerSlime.h"
#include "Character/GAS/Abilities/GA_CPPlayerGiant.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void UCPLevelTravelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::CapturePlayerPotionEffects);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::RestorePlayerPotionEffects);
}

void UCPLevelTravelSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
	PendingPlayerPotionEffects.Reset();
	Super::Deinitialize();
}

TOptional<FTimerHandle> UCPLevelTravelSubsystem::FindPotionDurationTimer(const UGameplayAbility& Ability)
{
	if (const UGA_CPPlayerGiant* Giant = Cast<UGA_CPPlayerGiant>(&Ability)) return Giant->GetDurationTimerHandle();
	if (const UCPGA_PlayerSlime* Slime = Cast<UCPGA_PlayerSlime>(&Ability)) return Slime->GetDurationTimerHandle();
	if (const UCPGA_PlayerEnemyStench* Stench = Cast<UCPGA_PlayerEnemyStench>(&Ability)) return Stench->GetDurationTimerHandle();
	if (const UCPGA_PlayerEnemyGust* Gust = Cast<UCPGA_PlayerEnemyGust>(&Ability)) return Gust->GetDurationTimerHandle();
	return {};
}

TOptional<float> UCPLevelTravelSubsystem::FindRestoredPotionDuration(const UGameplayAbility& Ability)
{
	const UWorld* World = Ability.GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const UCPLevelTravelSubsystem* Travel = GameInstance ? GameInstance->GetSubsystem<UCPLevelTravelSubsystem>() : nullptr;
	if (Travel && Travel->RestoringPotionEffect && Travel->RestoringPawn.Get() == Ability.GetAvatarActorFromActorInfo()
		&& Travel->RestoringPotionEffect->AbilityClass.Get() == Ability.GetClass())
	{
		return Travel->RestoringPotionEffect->RemainingSeconds;
	}
	return {};
}

void UCPLevelTravelSubsystem::CapturePlayerPotionEffects(const FWorldContext& WorldContext, const FString& MapName)
{
	UGameInstance* GameInstance = GetGameInstance();
	if (WorldContext.OwningGameInstance != GameInstance) return;

	PendingPlayerPotionEffects.Reset();
	UWorld* World = WorldContext.World();
	if (!World) return;

	for (ULocalPlayer* LocalPlayer : GameInstance->GetLocalPlayers())
	{
		APlayerController* Controller = LocalPlayer->GetPlayerController(World);
		APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
		if (!ASC) continue;

		TArray<FPotionEffectSnapshot> Effects;
		for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
		{
			const UGameplayAbility* Ability = Spec.GetPrimaryInstance();
			if (!Spec.IsActive() || !Ability) continue;

			const TOptional<FTimerHandle> Timer = FindPotionDurationTimer(*Ability);
			if (!Timer.IsSet()) continue;

			const FTimerManager& Timers = World->GetTimerManager();
			const float RemainingSeconds = Timers.GetTimerRemaining(Timer.GetValue());
			if (RemainingSeconds > 0.f)
			{
				Effects.Add({Ability->GetClass(), RemainingSeconds, Timers.GetTimerElapsed(Timer.GetValue())});
			}
		}

		if (!Effects.IsEmpty())
		{
			Effects.StableSort([](const FPotionEffectSnapshot& A, const FPotionEffectSnapshot& B)
			{
				return A.ElapsedSeconds > B.ElapsedSeconds;
			});
			PendingPlayerPotionEffects.Add(LocalPlayer, MoveTemp(Effects));
		}
	}
}

void UCPLevelTravelSubsystem::RestorePlayerPotionEffects(UWorld* World)
{
	if (!World || World->GetGameInstance() != GetGameInstance() || PendingPlayerPotionEffects.IsEmpty()) return;

	// LoadMap has started play and spawned local players before broadcasting this delegate.
	auto PlayerEffects = MoveTemp(PendingPlayerPotionEffects);
	for (const auto& Pair : PlayerEffects)
	{
		ULocalPlayer* LocalPlayer = Pair.Key.Get();
		APlayerController* Controller = LocalPlayer ? LocalPlayer->GetPlayerController(World) : nullptr;
		APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
		UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
		if (!ASC) continue;

		TGuardValue<TWeakObjectPtr<APawn>> PawnGuard(RestoringPawn, Pawn);
		for (const FPotionEffectSnapshot& Effect : Pair.Value)
		{
			const FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(Effect.AbilityClass);
			if (!Spec) continue;

			TGuardValue<const FPotionEffectSnapshot*> EffectGuard(RestoringPotionEffect, &Effect);
			ASC->TryActivateAbility(Spec->Handle);
		}
	}
}

void UCPLevelTravelSubsystem::TravelToLevel(TSoftObjectPtr<UWorld> TargetLevel, FName DestinationSpawnPointId)
{
	if (TargetLevel.IsNull())
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("TravelToLevel failed: 타겟 레벨 포인터 null."));

		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("TravelToLevel failed: 타겟 레벨이 없음"));

		return;
	}

	PreviousLevelName =
		FName(*UGameplayStatics::GetCurrentLevelName(World, true));

	// NAME_None도 정상적인 값으로 허용
	PendingSpawnPointId = DestinationSpawnPointId;

	UGameplayStatics::OpenLevelBySoftObjectPtr(World, TargetLevel);
}

FName UCPLevelTravelSubsystem::GetPendingSpawnPointId() const
{
	return PendingSpawnPointId;
}

void UCPLevelTravelSubsystem::ConsumePendingSpawnPointId()
{
	PendingSpawnPointId = NAME_None;
}
