// CPContainerContextBase.h

#include "UI/Context/CPContainerContextBase.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Character/CPPlayerController.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"

#include "CreatePotion.h"
#include "UI/Widgets/Common/Container/CPGridSlotWidgetBase.h"
#include "UI/Widgets/Common/Container/CPItemSlotWidget.h"
#include "UI/Widgets/Common/Container/Shop/CPShopPurchasePopupWidget.h"
#include "UI/Widgets/Common/Container/CPItemDetailPopupWidget.h"

#include "Components/CPInventoryComponent.h"
#include "Components/CPDropContainerComponent.h"
#include "Components/CPHandItemContainerComponent.h"

#include "Data/CPForageableItemData.h"
#include "Lab/Actor/CPAlchemyProp.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "UI/Widgets/Common/Container/CPInventoryMainWidget.h"

bool UCPContainerContextBase::HandleLeftClickOnly(UCPGridSlotWidgetBase* ClickedSlot)
{
    ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
    if (!PC) return false;

    // 무언가 들고 있는게 없으면
    if (!(PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->IsHoldingItem())){
        // UCPGridSlotWidgetBase를 UCPItemSlotWidget로 다운캐스팅 시도
        UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
        
        // (다운캐스팅 실패 or 다운캐스팅 이후에 ItemDA가 없으면) = 빈 슬롯이면
        if (!ItemSlot || !ItemSlot->CachedItemData.Instance.SourceItemData) return false;

        FContainerItem PoppedItem;
        if (ClickedSlot->OwnerContainer->PopItemFromContainer(ClickedSlot->SlotGridIndex, PoppedItem)){
            if (PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->BeginHoldingItem(
                PoppedItem, ClickedSlot->OwnerContainer, ClickedSlot->SlotGridIndex)){
                if (UCPItemDetailPopupWidget* Popup = PC->JustGetItemDetailPopup()){
                    Popup->HideDetail();
                }
            }
        }
        return true;
    }
    else{
        // Drop 컨테이너일 경우
        if (ClickedSlot->OwnerContainer->TargetContext == EUITargetContext::Drop){
            // 변신 중에는 드랍을 차단하고 커서에 든 아이템을 유지한다.
            const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->GetPawn());
            if (ASC && ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Slime")))) return true;

            const FContainerItem& HeldItem = PC->LeftClickPickedContainer->GetContainerItems()[0];

            // 한 번만 얻는 아이템은 버리지 않고 커서에 든 채로 둔다.
            if (HeldItem.Instance.SourceItemData && HeldItem.Instance.SourceItemData->bOneTimeItem) return true;

            int32 RemainingCount = HeldItem.Stacked;
            
            if (HeldItem.Instance.IsValid()){
                SpawnDroppedProp(HeldItem.Instance.SourceItemData, 1, PC->GetPawn(), HeldItem.Instance.CurrentEffects);
               --RemainingCount;
            }

            // 버린 이후에 개수가 0이면 
            if (RemainingCount <= 0){
                PC->LeftClickPickedContainer->ResetHoldingItem();
            }
            else{
                PC->LeftClickPickedContainer->SetContainerItemStack(0, RemainingCount);
            }

            return true;
        }

        bool bIsPlacedAll = ClickedSlot->OwnerContainer->TryPlaceHoldingItem(PC->LeftClickPickedContainer, ClickedSlot->ClickedGridIndex);
        
        // 모두 내려놓았으면 Hand의 아이템과 원본 컨테이너 정보를 초기화한다
        if (bIsPlacedAll){
            PC->LeftClickPickedContainer->ResetHoldingItem();
        }

        return true;
    }
}

bool UCPContainerContextBase::HandleCtrlLeftClick(UCPGridSlotWidgetBase* ClickedSlot)
{
    ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
    if (!PC) return false;

    UCPContainerMainWidget* InventoryUI = 
        PC->CachedInventoryComponent ? PC->CachedInventoryComponent->GetInventoryUIInstance() : nullptr;
    UCPContainerMainWidget* ExternalUI = InventoryUI ? InventoryUI->GetExternalContainerUI() : nullptr;
    UCPItemContainerComponent* TargetContainer = ExternalUI ? ExternalUI->GetTargetContainer() : nullptr;
    if (!TargetContainer || !IsSlotFromInventory(ClickedSlot, PC)) return false;

    UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
    if (!ItemSlot || !ItemSlot->CachedItemData.Instance.SourceItemData) return false;

    if (TargetContainer->TargetContext == EUITargetContext::Shop){
        UCPInventoryMainWidget* InventoryWidget = Cast<UCPInventoryMainWidget>(InventoryUI);

        UCPShopPurchasePopupWidget* Popup = InventoryWidget ? InventoryWidget->GetOrCreateShopPopup() : nullptr;

        if (Popup){
            Popup->OpenForSale(ClickedSlot->OwnerContainer, ClickedSlot->SlotGridIndex, TargetContainer, PC->CachedInventoryComponent);
        }

        return true;
    }

    return ClickedSlot->OwnerContainer->AutoInsertItemToTargetContainer(ClickedSlot->SlotGridIndex, TargetContainer);
}

bool UCPContainerContextBase::HandleShiftLeftClick(UCPGridSlotWidgetBase* ClickedSlot)
{
    ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
    // 이미 들고 있는 경우
    if (!PC || (PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->IsHoldingItem())) return false; 

    UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
    if (!ItemSlot || !ItemSlot->CachedItemData.Instance.IsValid() || ItemSlot->CachedItemData.Stacked < 2) return false;

    UCPInventoryMainWidget* InventoryUI = PC->CachedInventoryComponent
        ? Cast<UCPInventoryMainWidget>(PC->CachedInventoryComponent->GetInventoryUIInstance())
        : nullptr;

    UCPShopPurchasePopupWidget* Popup = InventoryUI ? InventoryUI->GetOrCreateShopPopup() : nullptr;

    if (Popup){
        Popup->OpenForSplit(ClickedSlot->OwnerContainer, ClickedSlot->SlotGridIndex);
    }
    return true;
}

bool UCPContainerContextBase::HandleAltLeftClick(UCPGridSlotWidgetBase* ClickedSlot)
{
    ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
    if (!PC) return false;

    // 수량을 차감하기 전에 변신 상태의 드랍 입력을 차단한다.
    const UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(PC->GetPawn());
    if (ASC && ASC->HasMatchingGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Slime")))) return true;

    if (!IsUsingInventoryOnly(PC)) return false;

    UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
    if (!ItemSlot || !ItemSlot->CachedItemData.Instance.SourceItemData) return false; // 빈 슬롯

    // 한 번만 얻는 아이템은 수량을 빼지 않는다.
    if (ItemSlot->CachedItemData.Instance.SourceItemData->bOneTimeItem) return true;

    // 삭제되기 전에 미리 값으로 떠둠 (RemoveItemFromContainer가 배열 항목을 지울 수 있으므로)
    UCPForageableItemData* ItemData = ItemSlot->CachedItemData.Instance.SourceItemData;
    TArray<FGameplayTag> EffectTags = ItemSlot->CachedItemData.Instance.CurrentEffects;

    // 스택 전체가 아니라 딱 1개만 차감
    if (!ClickedSlot->OwnerContainer->RemoveItemFromContainer(ClickedSlot->SlotGridIndex, 1)) return false;

    // TODO[Container] : 일단은 1개만 버리도록
    SpawnDroppedProp(ItemData, 1, PC->GetPawn(), EffectTags);

    return true;
}

bool UCPContainerContextBase::TryEquipItemAt(UCPItemContainerComponent* Container, int32 GridIndex)
{
    return false;
}

bool UCPContainerContextBase::IsUsingInventoryOnly(ACPPlayerController* PC) const
{
    if (!PC) return false;

    UCPContainerMainWidget* InventoryUI = PC->CachedInventoryComponent 
        ? PC->CachedInventoryComponent->GetInventoryUIInstance() : nullptr;

    return !InventoryUI || !InventoryUI->GetExternalContainerUI();
}

bool UCPContainerContextBase::IsSlotFromInventory(UCPGridSlotWidgetBase* ClickedSlot, ACPPlayerController* PC) const
{
    return ClickedSlot && ClickedSlot->OwnerContainer
        && PC && (ClickedSlot->OwnerContainer == PC->CachedInventoryComponent);
}

void UCPContainerContextBase::SpawnDroppedProp(UCPForageableItemData* ItemData, int32 Count, AActor* NearActor, const TArray<FGameplayTag>& EffectTags) const
{
    if (!ItemData || !NearActor || Count <= 0) return;

    // TSoftReference를 실제 메모리에 올리기
    TSubclassOf<ACPThrowablePropBase> PropClass = ItemData->AlchemyPropClass.LoadSynchronous();
    if (!PropClass){
        UE_LOG(LogContainer, Warning, TEXT("[Drop] [%s]의 AlchemyPropClass가 설정되지 않음"),
            *ItemData->DisplayName.ToString());
        return;
    }

    UWorld* World = NearActor->GetWorld();
    if (!World) return;

    FVector BaseLocation = NearActor->GetActorLocation() + NearActor->GetActorForwardVector() * 100.f;

    // Count만큼 개별 Prop을 생성하고 각 Prop에 EffectTags를 전달한다.
    // TODO[Container] : Prop이 수량을 지원하면 하나의 Prop으로 합쳐 드롭하도록 변경
    bool bPlayedDropSound = false;
    for (int32 i = 0; i < Count; ++i){
        FVector SpawnLoc = BaseLocation + FVector(FMath::RandRange(-50.f, 50.f), FMath::RandRange(-50.f, 50.f), 10.f);

        if (ACPThrowablePropBase* SpawnedProp = World->SpawnActor<ACPThrowablePropBase>(PropClass, SpawnLoc, FRotator::ZeroRotator)){
            SpawnedProp->InitializeFromItemData(ItemData, EffectTags);
            if (!bPlayedDropSound){
                const UCPInventoryComponent* Inventory = NearActor->FindComponentByClass<UCPInventoryComponent>();
                if (Inventory && Inventory->ItemDropSound) UGameplayStatics::PlaySoundAtLocation(NearActor, Inventory->ItemDropSound, SpawnLoc);
                bPlayedDropSound = true;
            }
        }
    }
}

bool UCPContainerContextBase::TrySellItemToShop(UCPItemContainerComponent* PlayerContainer, int32 SlotGridIndex, UCPItemContainerComponent* ShopContainer, UCPInventoryComponent* PlayerInventory) const
{
    if (!PlayerContainer || !ShopContainer || !PlayerInventory) return false;

    const FContainerItem* Item = PlayerContainer->GetContainerItems().FindByPredicate(
        [SlotGridIndex](const FContainerItem& It) { return It.GridIndex == SlotGridIndex; });

    if (!Item || !Item->Instance.SourceItemData) return false;

    UCPForageableItemData* ItemData = Item->Instance.SourceItemData;
    int32 SellCount = Item->Stacked;             // 스택 전체를 한 번에 판매
    int32 SellPricePerUnit = ItemData->GetSellPrice();

    // 판매 전에 값 복사 (RemoveItemFromContainer가 배열 항목을 지울 수 있으므로)
    FCPItemInstance InstanceCopy = Item->Instance;

    int32 Leftover = ShopContainer->TryGetItemFromInstance(InstanceCopy, SellCount);
    int32 ActuallySold = SellCount - Leftover;

    // 상점 재고 칸이 가득 차서 하나도 못 넘긴 경우
    if (ActuallySold <= 0) return false;

    PlayerContainer->RemoveItemFromContainer(SlotGridIndex, ActuallySold);
    PlayerInventory->TryGetMoney(SellPricePerUnit * ActuallySold);

    return true;
}

bool UCPContainerContextBase::HandleShowItemDetail(UCPGridSlotWidgetBase* ClickedSlot) const
{
    ACPPlayerController* PC = Cast<ACPPlayerController>(ClickedSlot->GetOwningPlayer());
    if (!PC) return false;

    UCPItemSlotWidget* ItemSlot = Cast<UCPItemSlotWidget>(ClickedSlot);
    if (!ItemSlot || !ItemSlot->CachedItemData.Instance.IsValid()) return false;

    if (UCPItemDetailPopupWidget* Popup = PC->GetOrCreateItemDetailPopup()){
        Popup->ShowDetail(ItemSlot->CachedItemData.Instance);
        return true;
    }

    return false;
}
