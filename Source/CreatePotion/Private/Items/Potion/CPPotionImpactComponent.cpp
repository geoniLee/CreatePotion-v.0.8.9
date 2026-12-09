#include "Items/Potion/CPPotionImpactComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Components/PrimitiveComponent.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "Items/Potion/CPExplosionCore.h"
#include "Items/Potion/CPIcePlatform.h"
#include "Items/Potion/GA/CPGA_Steam.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NPC/CPQuestNPC.h"
#include "NPC/CPAnimalNPC.h"

UCPPotionImpactComponent::UCPPotionImpactComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SteamAbilityClass = UCPGA_Steam::StaticClass();
	ExplosionCoreClass = ACPExplosionCore::StaticClass();
	IcePlatformClass = ACPIcePlatform::StaticClass();

	//Impact로 어떤 오브젝트틀을 검사할지
	EffectObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	EffectObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	EffectObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	EffectObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_PhysicsBody));
}

bool UCPPotionImpactComponent::EnableImpactProcessing(APawn* InInstigator)
{
	if (bImpactTriggered || !IsValid(InInstigator) || !IsValid(GetOwner()) || !GetOwner()->HasAuthority())
	{
		return false;
	}

	ImpactInstigator = InInstigator;
	bImpactProcessingEnabled = true;

	return true;
}

void UCPPotionImpactComponent::DisableImpactProcessing()
{
	bImpactProcessingEnabled = false;
	ImpactInstigator = nullptr;
}

bool UCPPotionImpactComponent::TryTriggerPotionImpact(const FHitResult& HitResult, const TArray<FGameplayTag>& PotionEffectTags)
{
	FHitResult NormalizedHitResult = HitResult;
	NormalizedHitResult.ImpactNormal = HitResult.ImpactNormal.GetSafeNormal();

	if (NormalizedHitResult.ImpactNormal.IsNearlyZero())
	{
		NormalizedHitResult.ImpactNormal = FVector::UpVector;
	}

	NormalizedHitResult.Normal = NormalizedHitResult.ImpactNormal;
	return TryCommitPotionImpact(NormalizedHitResult, PotionEffectTags);
}

bool UCPPotionImpactComponent::TryCommitPotionImpact(const FHitResult& HitResult, const TArray<FGameplayTag>& PotionEffectTags)
{
	if (!bImpactProcessingEnabled || bImpactTriggered || !IsValid(ImpactInstigator) || !IsValid(GetOwner()) || !GetOwner()->HasAuthority() || EffectRadius <= 0.0f)
	{
		return false;
	}

	// 반복 Hit와 Gameplay Event 재진입보다 먼저 첫 Impact를 확정한다.
	bImpactTriggered = true;
	bImpactProcessingEnabled = false;
	ResolvePotionEffectArea(HitResult, PotionEffectTags);
	ImpactInstigator = nullptr;

	return true;
}

float UCPPotionImpactComponent::GetEffectRadius(const TArray<FGameplayTag>& PotionEffectTags) const
{
	static const FGameplayTag Explosion = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Explosion"));
	return PotionEffectTags.Contains(Explosion) ? EffectRadius * ExplosionRadiusMultiplier : EffectRadius;
}

void UCPPotionImpactComponent::ResolvePotionEffectArea(const FHitResult& HitResult, const TArray<FGameplayTag>& PotionEffectTags)
{
	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(GetOwner());

	TArray<AActor*> OverlappedActors;
	UKismetSystemLibrary::SphereOverlapActors(this, HitResult.ImpactPoint, GetEffectRadius(PotionEffectTags), EffectObjectTypes, AActor::StaticClass(), ActorsToIgnore, OverlappedActors);

	TSet<AActor*> ProcessedActors;
	TSet<UAbilitySystemComponent*> ProcessedAbilitySystems;
	UAbilitySystemComponent* SourceAbilitySystem = ResolveSourceAbilitySystem();
	TArray<AActor*> EffectTargets;

	for (AActor* TargetActor : OverlappedActors)
	{
		if (!IsValid(TargetActor) || ProcessedActors.Contains(TargetActor)) continue;

		ProcessedActors.Add(TargetActor);
		
		if (ACPQuestNPC* LabNPC = Cast<ACPQuestNPC>(TargetActor)){
			LabNPC->HandleThrownPotionImpact(PotionEffectTags);
		}

		if (ACPAnimalNPC* AnimalNPC = Cast<ACPAnimalNPC>(TargetActor)) {
			AnimalNPC->HandleThrownPotionImpact(PotionEffectTags);
		}
		
		UAbilitySystemComponent* TargetAbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
		if (!IsValid(SourceAbilitySystem)) continue;
		if (!IsValid(TargetAbilitySystem) || ProcessedAbilitySystems.Contains(TargetAbilitySystem)) continue;

		ProcessedAbilitySystems.Add(TargetAbilitySystem);
		EffectTargets.Add(TargetActor);
	}

	// 최초 적중 대상에만 적용하며, 배열 순서와 관계없이 Slime을 먼저 완료한다.
	const FGameplayTag SlimeTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Slime"));
	if (PotionEffectTags.Contains(SlimeTag))
	{
		for (AActor* Target : EffectTargets)
		{
			if (!IsValid(Target)) continue;
			TryDispatchPotionEffectToTarget(Target, SlimeTag, HitResult, SourceAbilitySystem, UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target));
		}
	}

	TSet<FGameplayTag> DispatchedTags;
	DispatchedTags.Add(SlimeTag);
	const FGameplayTag SteamTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Steam"));
	// 폭발은 맞은 대상이 없어도 충돌 지점에서 진행한다. 대상에게 보내는 이벤트에 실어 주려고 전달보다 먼저 만든다.
	const FGameplayTag ExplosionTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Explosion"));
	ACPExplosionCore* ExplosionCore = PotionEffectTags.Contains(ExplosionTag) ? SpawnExplosionCore(HitResult) : nullptr;
	TArray<ACPBaseFieldActor*> ExplosionFieldTargets;
	for (const FGameplayTag& EffectTag : PotionEffectTags)
	{
		if (DispatchedTags.Contains(EffectTag)) continue;
		DispatchedTags.Add(EffectTag);
		if (EffectTag == SteamTag)
		{
			// Steam occupies the impact point even when no character was hit.
			if (IsValid(SourceAbilitySystem) && SteamAbilityClass)
			{
				FGameplayEventData Event;
				Event.EventTag = SteamTag;
				Event.Instigator = ImpactInstigator;
				Event.ContextHandle = SourceAbilitySystem->MakeEffectContext();
				Event.ContextHandle.AddHitResult(HitResult);
				FGameplayAbilitySpec Spec(SteamAbilityClass, 1, INDEX_NONE, GetOwner());
				SourceAbilitySystem->GiveAbilityAndActivateOnce(Spec, &Event);
			}
			continue;
		}
		const bool bExplosion = EffectTag == ExplosionTag && ExplosionCore;
		for (AActor* Target : EffectTargets)
		{
			if (!IsValid(Target)) continue;

			// 필드 액터의 Explosion은 지금 보내지 않고, 폭발 순간에 폭발 진행 액터가 전달한다.
			if (bExplosion)
			{
				if (ACPBaseFieldActor* FieldTarget = Cast<ACPBaseFieldActor>(Target))
				{
					ExplosionFieldTargets.Add(FieldTarget);
					continue;
				}
			}

			TryDispatchPotionEffectToTarget(Target, EffectTag, HitResult, SourceAbilitySystem, UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target), bExplosion ? ExplosionCore : nullptr);
		}
	}

	if (ExplosionCore)
	{
		ExplosionCore->StartExplosion(ExplosionFieldTargets);
	}

	// Freeze가 물에서 터지면 맞은 대상과 관계없이 그 자리가 언다.
	const FGameplayTag FreezeTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Freeze"));
	if (PotionEffectTags.Contains(FreezeTag) && IsWaterSurfaceComponent(HitResult.GetComponent()))
	{
		SpawnIcePlatform(HitResult);
	}
}

void UCPPotionImpactComponent::TryDispatchPotionEffectToTarget(AActor* TargetActor, FGameplayTag EffectTag, const FHitResult& HitResult, UAbilitySystemComponent* SourceAbilitySystem, UAbilitySystemComponent* TargetAbilitySystem, ACPExplosionCore* ExplosionCore)
{
	if (!EffectTag.IsValid() || !IsValid(TargetActor) || !IsValid(SourceAbilitySystem) || !IsValid(TargetAbilitySystem)) return;

	FGameplayEffectContextHandle EffectContext = SourceAbilitySystem->MakeEffectContext();
	EffectContext.AddInstigator(ImpactInstigator, GetOwner());
	EffectContext.AddSourceObject(GetOwner());
	EffectContext.AddOrigin(HitResult.ImpactPoint);
	EffectContext.AddHitResult(HitResult, true);

	FGameplayEventData EventData;
	EventData.EventTag = EffectTag;
	EventData.Instigator = ImpactInstigator;
	EventData.Target = TargetActor;
	EventData.OptionalObject = GetOwner();
	EventData.OptionalObject2 = ExplosionCore;
	EventData.ContextHandle = EffectContext;
	EventData.InstigatorTags = SourceAbilitySystem->GetOwnedGameplayTags();
	EventData.TargetTags = TargetAbilitySystem->GetOwnedGameplayTags();
	EventData.EventMagnitude = 1.0f;

	TargetAbilitySystem->HandleGameplayEvent(EffectTag, &EventData);
}

UAbilitySystemComponent* UCPPotionImpactComponent::ResolveSourceAbilitySystem() const
{
	UAbilitySystemComponent* SourceAbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ImpactInstigator);

	if (!IsValid(SourceAbilitySystem))
	{
		SourceAbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
	}

	return SourceAbilitySystem;
}

ACPExplosionCore* UCPPotionImpactComponent::SpawnExplosionCore(const FHitResult& HitResult)
{
	UWorld* World = GetWorld();
	if (!World || !ExplosionCoreClass) return nullptr;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Instigator = ImpactInstigator;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	return World->SpawnActor<ACPExplosionCore>(ExplosionCoreClass, HitResult.ImpactPoint, FRotator::ZeroRotator, SpawnParameters);
}

bool UCPPotionImpactComponent::IsWaterSurfaceComponent(const UPrimitiveComponent* Component)
{
	// Water 플러그인이 강·호수·바다의 충돌에 쓰는 프로필 이름(Config/DefaultEngine.ini)
	static const FName WaterCollisionProfileName(TEXT("WaterBodyCollision"));

	return IsValid(Component) && Component->GetCollisionProfileName() == WaterCollisionProfileName;
}

void UCPPotionImpactComponent::SpawnIcePlatform(const FHitResult& HitResult)
{
	UWorld* World = GetWorld();
	if (!World || !IcePlatformClass) return;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<AActor>(IcePlatformClass, HitResult.ImpactPoint, FRotator::ZeroRotator, SpawnParameters);
}

bool UCPPotionImpactComponent::IsImpactProcessingEnabled() const
{
	return bImpactProcessingEnabled;
}

bool UCPPotionImpactComponent::HasPotionImpactTriggered() const
{
	return bImpactTriggered;
}
