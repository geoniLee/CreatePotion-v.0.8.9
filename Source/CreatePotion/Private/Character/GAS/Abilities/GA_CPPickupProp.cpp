// GA_CPPickupProp.cpp

#include "Character/GAS/Abilities/GA_CPPickupProp.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "Character/CPCarryComponent.h"
#include "Components/CPInventoryComponent.h"
#include "GameFramework/Actor.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "Lab/Actor/CPThrowablePropBase.h"

UGA_CPPickupProp::UGA_CPPickupProp()
{
    InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

    FAbilityTriggerData TriggerData;
    TriggerData.TriggerTag = GetPickupEventTag();
    TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;

    AbilityTriggers.Add(TriggerData);
}

bool UGA_CPPickupProp::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
    if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    return IsValid(FindCarryComponent(ActorInfo));
}

void UGA_CPPickupProp::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
    Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

    if (!ActorInfo || !TriggerEventData){
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (!TriggerEventData->EventTag.MatchesTagExact(GetPickupEventTag())){
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    UCPCarryComponent* CarryComponent = FindCarryComponent(ActorInfo);

    if (!IsValid(CarryComponent)){
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    // FGameplayEventData::Target은 const AActor 포인터라서 Prop 조작을 위해 원래 포인터로 변환한다.
    AActor* TargetActor = const_cast<AActor*>(TriggerEventData->Target.Get());
    ACPThrowablePropBase* TargetProp = Cast<ACPThrowablePropBase>(TargetActor);

    if (!IsValid(TargetProp)){
        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }
    
    const FCPItemInstance InventoryInstance = TargetProp->GetWorkingIngredient().MakeInventoryInstance();
    
    if (InventoryInstance.IsValid()){
        AActor* AvatarActor = ActorInfo->AvatarActor.Get();
        UCPInventoryComponent* Inventory = IsValid(AvatarActor)
            ? AvatarActor->FindComponentByClass<UCPInventoryComponent>() : nullptr;
        if (!Inventory){
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }
        
        bool bCanStore = false;
        // 기존 스택에 추가할 수 있는지 확인
        for (const FContainerItem& ExistingItem : Inventory->ContainerItems){
            if (!UCPItemContainerComponent::AreInstancesStackable(ExistingItem.Instance, InventoryInstance)) continue;
            if (ExistingItem.Stacked >= Inventory->MaxStack) continue;
            
            bCanStore = true;
            break;
        }
        
        // 격자형 컨테이너의 빈 공간 확인
        if (!bCanStore && Inventory->ContainerType == EContainerType::Grid2D){
            bCanStore = Inventory->FindGridSpace(InventoryInstance.SourceItemData) != INDEX_NONE;
        }
        
        // 슬롯형 컨테이너의 빈 공간 확인
        if (!bCanStore && Inventory->ContainerType == EContainerType::Slot1D){
            for (int32 SlotIndex = 0; SlotIndex < Inventory->MaxSlots; ++SlotIndex){
                const bool bIsOccupied = Inventory->ContainerItems.ContainsByPredicate(
                    [SlotIndex](const FContainerItem& ExistingItem)
                    {
                        return ExistingItem.GridIndex == SlotIndex;
                    });
                if (bIsOccupied) continue;
                
                bCanStore = true;
                break;
            }
        }
        
        if (!bCanStore){
            EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
            return;
        }
    }
    
    const bool bWasReplacing = CarryComponent->HasHeldProp() && CarryComponent->GetHeldProp() != TargetProp;
    const bool bPickupSucceeded = CarryComponent->ReplaceHeldProp(TargetProp);

    if (!bPickupSucceeded){
        UE_LOG(LogTemp, Warning, TEXT("[PickupAbility] Prop 부착 실패: %s"), *GetNameSafe(TargetProp));

        EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
        return;
    }

    if (bWasReplacing){
        UE_LOG(LogTemp, Log, TEXT("[PickupAbility] Prop 교체 성공: %s"), *GetNameSafe(TargetProp));
    }
    else{
        UE_LOG(LogTemp, Log, TEXT("[PickupAbility] Prop 부착 성공: %s"), *GetNameSafe(TargetProp));
    }

    // 처음 제작한 포션이면 신규 포션 팝업 요청
    // UGameInstance* GameInstance = TargetProp->GetGameInstance();
    // if (UCPCodexSubsystem* CodexSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPCodexSubsystem>() : nullptr)
    // {
    //     CodexSubsystem->HandlePotionPickedUp(TargetProp->GetWorkingIngredient());
    // }

    EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}

UCPCarryComponent* UGA_CPPickupProp::FindCarryComponent(const FGameplayAbilityActorInfo* ActorInfo) const
{
    if (!ActorInfo)
    {
        return nullptr;
    }

    AActor* AvatarActor = ActorInfo->AvatarActor.Get();

    if (!IsValid(AvatarActor))
    {
        return nullptr;
    }

    return AvatarActor->FindComponentByClass<UCPCarryComponent>();
}

const FGameplayTag& UGA_CPPickupProp::GetPickupEventTag()
{
    static const FGameplayTag PickupEventTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Event.Carry.Pickup")));
    return PickupEventTag;
}
