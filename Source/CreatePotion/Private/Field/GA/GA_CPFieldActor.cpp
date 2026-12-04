#include "Field/GA/GA_CPFieldActor.h"
#include "AbilitySystemComponent.h"
#include "Engine/HitResult.h"
#include "Field/Actor/CPBaseFieldActor.h"

UGA_CPFieldActor::UGA_CPFieldActor()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UGA_CPFieldActor::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!ActorInfo || !TriggerEventData)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		
		return;
	}
	
	ACPBaseFieldActor* FieldActor = Cast<ACPBaseFieldActor>(ActorInfo->AvatarActor.Get());
	if (!FieldActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		
		return;
	}
	
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		
		return;
	}
	
	if (StateEffectClass)
	{
		FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
	
		EffectContext.AddSourceObject(this);
	
		FGameplayEffectSpecHandle EffectSpec =
			ASC->MakeOutgoingSpec(StateEffectClass, GetAbilityLevel(Handle, ActorInfo), EffectContext);
	
		if (!EffectSpec.IsValid())
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		
			return;
		}
	
		ASC->ApplyGameplayEffectSpecToSelf(*EffectSpec.Data.Get());
	}
	
	// 포션 충돌 처리가 넣어 준 충돌 위치를 함께 넘긴다. 위치가 없는 이벤트는 액터 위치로 대신한다.
	const FHitResult* HitResult = TriggerEventData->ContextHandle.GetHitResult();
	const FVector ImpactPoint = HitResult ? FVector(HitResult->ImpactPoint) : FieldActor->GetActorLocation();

	FieldActor->ExecutePotionReactionAt(TriggerEventData->EventTag,
		const_cast<AActor*>(TriggerEventData->Instigator.Get()), ImpactPoint);
	
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
