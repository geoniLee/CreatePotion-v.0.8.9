// CPItemContainerComponent.h

#include "Components/CPItemContainerComponent.h"
#include "CreatePotion.h"   // 로그용 헤더
#include "Character/CPCarryComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPHandItemContainerComponent.h"
#include "Data/CPForageableItemData.h"
#include "Lab/Actor/CPThrowablePropBase.h"

UCPItemContainerComponent::UCPItemContainerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UCPItemContainerComponent::TryGetItemFromData(UCPForageableItemData* InItemData, int32 Count)
{
    FCPItemInstance Instance;
    Instance.SourceItemData = InItemData;
    return TryGetItemFromInstance(Instance, Count);
}

int32 UCPItemContainerComponent::TryGetItemFromInstance(const FCPItemInstance& InInstance, int32 Count)
{
    if (!InInstance.SourceItemData || Count <= 0) return Count;

    if (!CanAcceptInstance(InInstance))
    {
        UE_LOG(LogContainer, Log, TEXT("TryGetItem 거부: [%s]는 이 컨테이너에 넣을 수 없습니다."),
            *InInstance.SourceItemData->DisplayName.ToString());
        return Count;
    }

    // 이미 기존 아이템이 존재하는지 확인 후, 존재한다면 Stack
    for (FContainerItem& Item : ContainerItems){
        if (AreInstancesStackable(Item.Instance, InInstance) && Item.Stacked < MaxStack){
            int32 SpaceLeft = MaxStack - Item.Stacked;
            int32 AmountToAdd = FMath::Min(Count, SpaceLeft);

            Item.Stacked += AmountToAdd;
            Count -= AmountToAdd;

            // 남은 수량이 없으면 = 완벽하게 다 Stack되었으면
            if (Count <= 0){
                OnContainerUpdated.Broadcast(); // 컨테이너 UI 업데이트
                return 0;
            }
        }
    }

    // 남은 수량이 있다면 새로운 칸에 분할해서 넣기
    while (Count > 0){
        int32 AmountToAdd = FMath::Min(Count, MaxStack);
        int32 FoundIndex = -1;
        bool bHasSpace = false;

        // 컨테이너 타입에 따라 빈 공간을 찾는 방식을 다르게 적용
        if (ContainerType == EContainerType::Grid2D){
            FoundIndex = FindGridSpace(InInstance.SourceItemData);
            bHasSpace = (FoundIndex != -1);     // FoundIndex가 -1이 아니면 자리를 찾은 것
        }
        else if (ContainerType == EContainerType::Slot1D){
            bHasSpace = FindSlotSpace(FoundIndex);
        }

        // 공간이 충분하면 아이템을 컨테이너에 넣기
        if (bHasSpace){
            FContainerItem NewItem;
            NewItem.Instance = InInstance;
            NewItem.Stacked = AmountToAdd;
            NewItem.GridIndex = FoundIndex;

            ContainerItems.Add(NewItem);
            Count -= AmountToAdd;
        }
        else break;
    }
    // UI 업데이트 Broadcast
    OnContainerUpdated.Broadcast();
    return Count;
}

bool UCPItemContainerComponent::IsGridSpaceEnough(int32 TargetIndex, int32 ItemWidth, int32 ItemHeight) const
{
    if (TargetIndex < 0)
    {
        return false;
    }
    // 넣고자 하는 목표 위치의 2D 좌표 (X, Y)
    int32 TargetCol = TargetIndex % Columns;
    int32 TargetRow = TargetIndex / Columns;

    // 컨테이너 경계선 검사
    if (TargetCol + ItemWidth > Columns || TargetRow + ItemHeight > Rows)
    {
        return false; // 컨테이너 밖으로 아이템이 넘치면 불가능하다고 알리기
    }

    // 컨테이너 내 기존 아이템과 충돌 검사
    for (const FContainerItem& ExistingItem : ContainerItems)
    {
        if (!ExistingItem.Instance.SourceItemData || ExistingItem.GridIndex < 0) continue;

        // 기존 아이템의 위치 (X, Y)
        int32 ExCol = ExistingItem.GridIndex % Columns;
        int32 ExRow = ExistingItem.GridIndex / Columns;

        // 기존 아이템의 가로/세로 (회전되어 있다면 Width와 Height를 바꿔서 계산)
        int32 ExW = ExistingItem.bIsRotated ? ExistingItem.Instance.SourceItemData->ContainerSizeY : ExistingItem.Instance.SourceItemData->ContainerSizeX;
        int32 ExH = ExistingItem.bIsRotated ? ExistingItem.Instance.SourceItemData->ContainerSizeX : ExistingItem.Instance.SourceItemData->ContainerSizeY;

        // Overlap 판별
        bool bOverlapX = (TargetCol < ExCol + ExW) && (TargetCol + ItemWidth > ExCol);
        bool bOverlapY = (TargetRow < ExRow + ExH) && (TargetRow + ItemHeight > ExRow);

        // X축도 겹치고 Y축 둘 다 Overlap될 때
        if (bOverlapX && bOverlapY)
        {
            return false;
        }
    }

    // 경계선도 안 넘고, 겹치는 아이템도 없다면 true를 반환하여 빈 공간임을 알림
    return true;
}

bool UCPItemContainerComponent::CanStoreItem(const FCPItemInstance& InInstance)
{
    for (const FContainerItem& Item : ContainerItems){
        if (!AreInstancesStackable(Item.Instance, InInstance)) continue;
        if (Item.Stacked >= MaxStack) continue;
        return true;
    }
    
    if (ContainerType == EContainerType::Grid2D){
        return FindGridSpace(InInstance.SourceItemData) != INDEX_NONE;
    }
    else if (ContainerType == EContainerType::Slot1D){
        int32 FoundIndex = INDEX_NONE;
        return FindSlotSpace(FoundIndex);
    }
    return false;
}

void UCPItemContainerComponent::InitializeContainer(const UCPItemContainerComponent& Source)
{
    ContainerType = Source.ContainerType;
    Columns = Source.Columns;
    Rows = Source.Rows;
    MaxSlots = Source.MaxSlots;
    MaxStack = Source.MaxStack;
    ContainerItems = Source.ContainerItems;
}

void UCPItemContainerComponent::AddContainerItem(const FContainerItem& InItem)
{
    ContainerItems.Add(InItem);
    OnContainerUpdated.Broadcast();
}

void UCPItemContainerComponent::ReplaceContainerItems(TArray<FContainerItem> InItems)
{
    ContainerItems = MoveTemp(InItems);
    OnContainerUpdated.Broadcast();
}

void UCPItemContainerComponent::MoveContainerItemsFrom(UCPItemContainerComponent& Source)
{
    ContainerItems = MoveTemp(Source.ContainerItems);
    OnContainerUpdated.Broadcast();
}

void UCPItemContainerComponent::ClearContainerItems()
{
    ContainerItems.Empty();
    OnContainerUpdated.Broadcast();
}

void UCPItemContainerComponent::ResetContainerItems()
{
    ContainerItems.Reset();
    OnContainerUpdated.Broadcast();
}

void UCPItemContainerComponent::SetContainerItemStack(int32 ArrayIndex, int32 NewStack)
{
    ContainerItems[ArrayIndex].Stacked = NewStack;
    OnContainerUpdated.Broadcast();
}

int32 UCPItemContainerComponent::FindItemArrayIndexCoveringGridIndex(int32 QueryIndex) const
{
    if (QueryIndex < 0 || ContainerType != EContainerType::Grid2D)
    {
        // Slot1D는 애초에 칸 하나=아이템 하나라 기존 방식(정확히 일치)이면 충분
        return ContainerItems.IndexOfByPredicate(
            [QueryIndex](const FContainerItem& It) { return It.GridIndex == QueryIndex; });
    }

    int32 QueryCol = QueryIndex % Columns;
    int32 QueryRow = QueryIndex / Columns;

    for (int32 i = 0; i < ContainerItems.Num(); ++i)
    {
        const FContainerItem& Item = ContainerItems[i];
        if (!Item.Instance.SourceItemData || Item.GridIndex < 0) continue;

        int32 ItemCol = Item.GridIndex % Columns;
        int32 ItemRow = Item.GridIndex / Columns;
        int32 ItemW = Item.bIsRotated ? Item.Instance.SourceItemData->ContainerSizeY : Item.Instance.SourceItemData->ContainerSizeX;
        int32 ItemH = Item.bIsRotated ? Item.Instance.SourceItemData->ContainerSizeX : Item.Instance.SourceItemData->ContainerSizeY;

        // 클릭한 칸이 이 아이템의 바운딩 박스 안에 들어오는지
        if (QueryCol >= ItemCol && QueryCol < ItemCol + ItemW &&
            QueryRow >= ItemRow && QueryRow < ItemRow + ItemH)
        {
            return i;
        }
    }
    return INDEX_NONE;
}

int32 UCPItemContainerComponent::FindGridSpace(UCPForageableItemData* ItemData)
{
    if (!ItemData) return INDEX_NONE;

    int32 ItemW = ItemData->ContainerSizeX;
    int32 ItemH = ItemData->ContainerSizeY;
    int32 TotalSlots = Columns * Rows;

    // 정방향으로 가방 맨 앞부터 끝까지 빈 곳이 있나 찾기
    for (int32 i = 0; i < TotalSlots; ++i){
        if (IsGridSpaceEnough(i, ItemW, ItemH)) return i;
    }

    return INDEX_NONE; // Grid Index가 -1이면 자리가 없는 경우 = 임시 인벤토리로
}

bool UCPItemContainerComponent::SetMaxSlots(int32 NewMaxSlots)
{
    if (ContainerType != EContainerType::Slot1D)
    {
        return false;
    }

    NewMaxSlots = FMath::Clamp(NewMaxSlots, FMath::Max(1, MinSlotLimit), FMath::Max(MinSlotLimit, MaxSlotLimit));

    // 한계에 도달해서 변화가 없으면 false (디버그 PrintString / 구매 UI에서 실패 처리용)
    if (NewMaxSlots == MaxSlots)
    {
        return false;
    }

    // 줄어드는 칸에 아이템이 남아 있으면 거부 (아이템 유실 방지)
    for (const FContainerItem& Item : ContainerItems)
    {
        if (Item.Instance.SourceItemData && Item.GridIndex >= NewMaxSlots)
        {
            return false;
        }
    }

    MaxSlots = NewMaxSlots;
    OnContainerLayoutChanged.Broadcast();
    return true;
}

bool UCPItemContainerComponent::FindSlotSpace(int32& OutGridIndex)
{
    // 0번 슬롯부터 MaxSlots-1 번 슬롯까지 차례로 확인
    for (int32 SlotIndex = 0; SlotIndex < MaxSlots; ++SlotIndex)
    {
        bool bIsOccupied = false;

        // 현재 인벤토리 아이템 중에 이 번호를 차지하고 있는 게 있는지 검사
        for (const FContainerItem& Item : ContainerItems)
        {
            if (Item.GridIndex == SlotIndex)
            {
                bIsOccupied = true;
                break;
            }
        }

        // 차지한 아이템이 없다면
        if (!bIsOccupied)
        {
            OutGridIndex = SlotIndex;
            return true;
        }
    }

    return false; // 모든 슬롯이 꽉 찼을 경우
}

bool UCPItemContainerComponent::RemoveItemFromContainer(int32 TargetGridIndex, int32 AmountToRemove) 
{
    for (int32 i = 0; i < ContainerItems.Num(); ++i){
        if (ContainerItems[i].GridIndex == TargetGridIndex){
            // 가진 개수가 뺄 개수보다 많거나 같을 때만 허용
            if (ContainerItems[i].Stacked >= AmountToRemove){
                ContainerItems[i].Stacked -= AmountToRemove;

                // 만약 다 빼서 0개가 되었다면 배열에서 삭제
                if (ContainerItems[i].Stacked <= 0){
                    const FCPItemInstance RemovedInstance = ContainerItems[i].Instance;
                    ContainerItems.RemoveAt(i);

                    APawn* Pawn = Cast<APawn>(GetOwner());
                    ACPPlayerController* PC = Pawn ? Cast<ACPPlayerController>(Pawn->GetController()) : nullptr;
                    if (PC){
                        const UCPCarryComponent* Carry = Pawn->FindComponentByClass<UCPCarryComponent>();
                        const ACPThrowablePropBase* HeldProp = Carry ? Carry->GetHeldProp() : nullptr;

                        if (IsValid(HeldProp) && HeldProp->IsBackedByInventory()
                            && AreInstancesStackable(RemovedInstance, HeldProp->GetWorkingIngredient().MakeInventoryInstance())){
                            PC->OnCarryHeldProp();
                        }
                    }

                    if (ContainerItems.IsEmpty()){
                        if (UCPHandItemContainerComponent* HandContainer = Cast<UCPHandItemContainerComponent>(this)){
                            HandContainer->ResetHoldingItem();
                            return true;
                        }
                    }
                }

                // UI 갱신 Broadcast
                OnContainerUpdated.Broadcast();
                return true;
            }
            break;
        }
    }
    return false;
}

bool UCPItemContainerComponent::CanPlaceItemAt(const FContainerItem& Item, int32 TargetIndex) const
{
    if (TargetIndex < 0 || !Item.Instance.IsValid() || !CanAcceptInstance(Item.Instance))
    {
        return false;
    }

    // 다른 아이템이 그 칸을 차지하고 있으면 불가능
    if (FindItemArrayIndexCoveringGridIndex(TargetIndex) != INDEX_NONE)
    {
        return false;
    }

    if (ContainerType == EContainerType::Slot1D)
    {
        return TargetIndex < MaxSlots;
    }

    const UCPForageableItemData* Data = Item.Instance.SourceItemData;
    int32 W = Item.bIsRotated ? Data->ContainerSizeY : Data->ContainerSizeX;
    int32 H = Item.bIsRotated ? Data->ContainerSizeX : Data->ContainerSizeY;
    return IsGridSpaceEnough(TargetIndex, W, H);
}

// 신규 추가
TMap<FName, int32> UCPItemContainerComponent::GetItemCountsByID() const
{
    TMap<FName, int32> Result;
    for (const FContainerItem& Item : ContainerItems)
    {
        if (Item.Instance.SourceItemData)
        {
            FName ItemID = Item.Instance.SourceItemData->GetFName();
            Result.FindOrAdd(ItemID) += Item.Stacked;

            if (Item.Instance.SourceItemData->bIsPotion)
            {
                Result.FindOrAdd(GetAnyPotionID()) += Item.Stacked;
            }
        }
    }
    return Result;
}

// 신규 추가
bool UCPItemContainerComponent::RemoveItemByID(FName ItemID, int32 AmountToRemove)
{
    int32 Remaining = AmountToRemove;

    for (int32 i = ContainerItems.Num() - 1; i >= 0 && Remaining > 0; --i)
    {
        const UCPForageableItemData* Data = ContainerItems[i].Instance.SourceItemData;
        const bool bMatch = Data &&
            (ItemID == GetAnyPotionID() ? Data->bIsPotion : Data->GetFName() == ItemID);

        if (bMatch)
        {
            int32 ToRemove = FMath::Min(Remaining, ContainerItems[i].Stacked);
            ContainerItems[i].Stacked -= ToRemove;
            Remaining -= ToRemove;

            if (ContainerItems[i].Stacked <= 0)
            {
                ContainerItems.RemoveAt(i);
            }
        }
    }

    if (Remaining < AmountToRemove)
    {
        // 하나라도 뺐으면 UI 갱신 필요
        OnContainerUpdated.Broadcast();
    }

    return Remaining <= 0;   // 요구한 수량을 전부 뺐으면 성공
}
bool UCPItemContainerComponent::PopItemFromContainer(int32 TargetGridIndex, FContainerItem& OutPoppedItem)
{
    int32 ArrayIdx = ContainerItems.IndexOfByPredicate(
        [TargetGridIndex](const FContainerItem& It) { return It.GridIndex == TargetGridIndex; });

    if (ArrayIdx == INDEX_NONE)
    {
        return false;
    }

    OutPoppedItem = ContainerItems[ArrayIdx];
    ContainerItems.RemoveAt(ArrayIdx);
    OnContainerUpdated.Broadcast(); // 집는 즉시 화면에서 빈 칸으로 보이도록 UI 업데이트를 위한 Broadcast
    return true;
}

bool UCPItemContainerComponent::AutoInsertItemToTargetContainer(int32 SourceGridIndex, UCPItemContainerComponent* TargetContainer)
{
    // 옮기려는 컨테이너가 유효하지 않거나 자기 자신에게 옮기는 시도라면 무시
    if (!TargetContainer || TargetContainer == this) return false;

    // 옮길 아이템 찾기
    FContainerItem* ItemToMove = nullptr;
    for (FContainerItem& Item : ContainerItems){
        if (Item.GridIndex == SourceGridIndex){
            ItemToMove = &Item;
            break;
        }
    }

    // 아이템이 없거나 데이터가 비어있으면 실패
    if (!ItemToMove || !ItemToMove->Instance.SourceItemData) return false;

    // 안전하게 데이터 복사해두기 (배열이 수정될 수 있으므로)
    // Instance 전체를 복사해야 CurrentEffects(포션 효과), bIsSeed가 유지됨
    const FCPItemInstance InstanceCopy = ItemToMove->Instance;
    UCPForageableItemData* DataAsset = InstanceCopy.SourceItemData;
    int32 OriginalCount = ItemToMove->Stacked;

    // 대상(Target) 컨테이너에 아이템 밀어 넣기
    int32 LeftoverCount = TargetContainer->TryGetItemFromInstance(InstanceCopy, OriginalCount);
    int32 TransferredCount = OriginalCount - LeftoverCount;

    // 1개 이상이 성공적으로 넘어갔다면 갯수 차감
    if (TransferredCount > 0)
    {
        RemoveItemFromContainer(SourceGridIndex, TransferredCount);
        UE_LOG(LogContainer, Log, TEXT("[%s] 로 아이템 이동 성공 (총 %d개 중 %d개 이동)"), 
            *DataAsset->DisplayName.ToString(), OriginalCount, TransferredCount);
        return true;
    }

    UE_LOG(LogContainer, Warning, TEXT("[%s] 대상 컨테이너 공간 부족"), 
        *DataAsset->DisplayName.ToString());
    return false;
}

bool UCPItemContainerComponent::TryPlaceHoldingItem(UCPItemContainerComponent* HandContainer, int32 TargetIndex)
{
    if (!HandContainer || HandContainer->ContainerItems.Num() == 0) return false;

    APawn* HandOwner = Cast<APawn>(HandContainer->GetOwner());
    ACPPlayerController* PC = HandOwner ? Cast<ACPPlayerController>(HandOwner->GetController()) : nullptr;
    const bool bIsPlayerHand = PC && HandContainer == PC->LeftClickPickedContainer;

    FContainerItem HeldItem = HandContainer->ContainerItems[0];
    int32 ItemW = HeldItem.bIsRotated ? HeldItem.Instance.SourceItemData->ContainerSizeY : HeldItem.Instance.SourceItemData->ContainerSizeX;
    int32 ItemH = HeldItem.bIsRotated ? HeldItem.Instance.SourceItemData->ContainerSizeX : HeldItem.Instance.SourceItemData->ContainerSizeY;

    // 바운딩 박스 기준으로 "이 칸을 덮고 있는 아이템"을 찾음
    int32 TargetArrayIdx = FindItemArrayIndexCoveringGridIndex(TargetIndex);
    bool bTargetEmpty = (TargetArrayIdx == INDEX_NONE);

    // Case A : 빈 칸
    if (bTargetEmpty){
        bool bCanPlace = (ContainerType == EContainerType::Grid2D)
            ? IsGridSpaceEnough(TargetIndex, ItemW, ItemH) : (TargetIndex < MaxSlots);

        if (!bCanPlace || !CanAcceptInstance(HeldItem.Instance)) return false;

        // MaxStack까지만 내려놓고 나머지는 손에 남김 (가마솥: 1칸에 1개)
        const int32 AmountToPlace = FMath::Min(HeldItem.Stacked, MaxStack);
        const int32 Remaining = HeldItem.Stacked - AmountToPlace;

        FContainerItem NewItem = HeldItem;
        NewItem.GridIndex = TargetIndex;
        NewItem.Stacked = AmountToPlace;
        ContainerItems.Add(NewItem);
        OnContainerUpdated.Broadcast();

        if (Remaining > 0){
            HandContainer->ContainerItems[0].Stacked = Remaining;
            HandContainer->OnContainerUpdated.Broadcast();
            return false;
        }

        HandContainer->ContainerItems.Empty();
        if (bIsPlayerHand){
            PC->UpdateSlotPlace(NewItem.GridIndex, HeldItem.Instance);
        }
        HandContainer->OnContainerUpdated.Broadcast();
        return true;
    }

    FContainerItem ExistingItem = ContainerItems[TargetArrayIdx];

    // Case B : 같은 타입 -> 스택 합치기 (기존 로직 그대로, 위치 무관)
    if (UCPItemContainerComponent::AreInstancesStackable(ExistingItem.Instance, HeldItem.Instance)){
        int32 SpaceLeft = MaxStack - ExistingItem.Stacked;
        int32 AmountToMove = FMath::Min(HeldItem.Stacked, SpaceLeft);
        if (AmountToMove <= 0) return false;

        ContainerItems[TargetArrayIdx].Stacked += AmountToMove;
        int32 Remaining = HeldItem.Stacked - AmountToMove;
        OnContainerUpdated.Broadcast();

        if (Remaining <= 0){
            HandContainer->ContainerItems.Empty();
            if (bIsPlayerHand){
                PC->UpdateSlotPlace(ExistingItem.GridIndex, HeldItem.Instance);
            }
            HandContainer->OnContainerUpdated.Broadcast();
            return true;
        }
        else{
            HandContainer->ContainerItems[0].Stacked = Remaining;
            HandContainer->OnContainerUpdated.Broadcast();
            return false;
        }
    }
    // Case C : Swap
    else{
        // 들고 있는 수량이 MaxStack을 넘으면 Swap 불가 (손에 두 종류를 들 수 없음)
        if (HeldItem.Stacked > MaxStack) return false;

        // 빠질 기존 아이템(TargetIndex)을 제외하고 받을 수 있는지 검사 (예: 가마솥 중복 재료)
        if (!CanAcceptInstance(HeldItem.Instance, ExistingItem.GridIndex)) return false;

        // 기존 아이템을 먼저 배열에서 완전히 제거
        ContainerItems.RemoveAt(TargetArrayIdx);

        // 기존 아이템이 사라진 상태에서 클릭한 위치(TargetIndex)에 Holding 아이템이 들어갈 수 있는지 검사
        bool bCanPlace = (ContainerType == EContainerType::Grid2D)
            ? IsGridSpaceEnough(TargetIndex, ItemW, ItemH) : (TargetIndex < MaxSlots);

        if (!bCanPlace){
            // 자리가 안 나오면 방금 지운 기존 아이템을 그대로 복구하고 실패 처리
            ContainerItems.Add(ExistingItem);
            return false;
        }

        // (bCanPlace == true)배치가 가능하다면 Holding 아이템을 클릭한 자리에 배치
        FContainerItem NewItem = HeldItem;
        NewItem.GridIndex = TargetIndex;
        ContainerItems.Add(NewItem);
        OnContainerUpdated.Broadcast();

        // 이제 Hand로 기존 아이템을 Swap
        ExistingItem.GridIndex = 0;
        HandContainer->ContainerItems[0] = ExistingItem;
        if (bIsPlayerHand){
            PC->UpdateSlotPlace(NewItem.GridIndex, HeldItem.Instance);
        }
        HandContainer->OnContainerUpdated.Broadcast();
        return false; // 손은 안 비었음 - 대신 기존 아이템을 들게 됨
    }
}

bool UCPItemContainerComponent::AreInstancesStackable(const FCPItemInstance& A, const FCPItemInstance& B)
{
    if (A.SourceItemData != B.SourceItemData) return false;

    if (A.CurrentEffects.Num() != B.CurrentEffects.Num()) return false;

    for (const FGameplayTag& Tag : A.CurrentEffects){
        if (!B.CurrentEffects.Contains(Tag)) return false;
    }

    // 모든 비교 후 동일하다면 Stack 가능하다고 true 리턴
    return true;
}
