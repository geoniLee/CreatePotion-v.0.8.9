// Fill out your copyright notice in the Description page of Project Settings.


#include "Lab/Component/Interact/CPCauldronComponent.h"

#include "Blueprint/UserWidget.h"
#include "Character/CPCarryComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPLabContainerComponent.h"
#include "Components/CPItemContainerComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Data/CPForageableItemData.h"
#include "Data/CPTagDefinitionTypes.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "GameFramework/Pawn.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "GameMode/CPLabGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Lab/Actor/CPAlchemyProp.h"
#include "Settings/CPDTSettings.h"
#include "TimerManager.h"
#include "Components/CPInventoryComponent.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "UI/Widgets/Lab/CPCauldronWidget.h"

UCPCauldronComponent::UCPCauldronComponent(): 
	MaxSlotCount(4), 
	UpImpulse(5000.f), 
	RandomImpulseMin(2000.f),
	RandomImpulseMax(4000.f)
{
	InteractionPrompt = FText::FromString(TEXT("재료를 넣어주세요"));
}

void UCPCauldronComponent::BeginPlay()
{
	Super::BeginPlay();
	
	// BP 가마솥에 배치한 내부 Trigger 탐색
	BoundIngredientTrigger = Cast<UPrimitiveComponent>(IngredientTrigger.GetComponent(GetOwner()));

	if (BoundIngredientTrigger){
		BoundIngredientTrigger->OnComponentBeginOverlap.AddUniqueDynamic(
				this, &UCPCauldronComponent::HandleIngredientOverlap);
	}
	
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UCPCauldronSubsystem* CauldronSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPCauldronSubsystem>() : nullptr;
	if (!CauldronSubsystem) return;
	
	CauldronSubsystem->RegisterCauldron(this);
}

void UCPCauldronComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{	
	if (BoundIngredientTrigger){
		BoundIngredientTrigger->OnComponentBeginOverlap.RemoveDynamic(
				this, &UCPCauldronComponent::HandleIngredientOverlap);

		BoundIngredientTrigger = nullptr;
	}
	
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UCPCauldronSubsystem* CauldronSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPCauldronSubsystem>() : nullptr;
	if (CauldronSubsystem){
		CauldronSubsystem->UnRegisterCauldron(this);
	}
	
	Super::EndPlay(EndPlayReason);
}

void UCPCauldronComponent::BeginFocus(AActor* Interactor)
{
	Super::BeginFocus(Interactor);
	
	if (!InteractionWidgetComp) return;
	
	UUserWidget* UserWidget =InteractionWidgetComp->GetUserWidgetObject();
	if (UCPCauldronWidget* CauldronWidget = Cast<UCPCauldronWidget>(UserWidget)){
		CauldronWidget->SetCauldronComponent(this);
	}
}

bool UCPCauldronComponent::TryInteract(AActor* Interactor)
{
	if (!Super::TryInteract(Interactor)) return false;
	if (!IsValid(Interactor) || !BoundIngredientTrigger) return false;

	if (!bUseSlotUI){
		OnCauldronInteracted.Broadcast();
		return true;
	}
	
	const APawn* InteractorPawn = Cast<APawn>(Interactor);
	ACPPlayerController* PC = InteractorPawn ? Cast<ACPPlayerController>(InteractorPawn->GetController()) : nullptr;
	UCPLabContainerComponent* SlotContainer = GetOwner() ? GetOwner()->FindComponentByClass<UCPLabContainerComponent>() : nullptr;

	// UI처리 전 손에 든 Prop의 수납을 시도한다
	UCPCarryComponent* Carry = InteractorPawn ? InteractorPawn->FindComponentByClass<UCPCarryComponent>() : nullptr;
	if (PC && Carry && Carry->HasHeldProp()){
		PC->OnCarryHeldProp();
		
		// 수납하지 못했으면 기존 내려놓기 경로를 사용한다.
		if (Carry->HasHeldProp()) Carry->ResetCarryState();
	}

	if (!PC || !SlotContainer){
		OnCauldronInteracted.Broadcast();
		return false;
	}
	
	UCPInventoryComponent* Inventory = InteractorPawn->FindComponentByClass<UCPInventoryComponent>();
	UCPContainerMainWidget* InventoryUI = Inventory ? Inventory->GetInventoryUIInstance() : nullptr;
	UCPContainerMainWidget* ExistingUI = InventoryUI ? InventoryUI->GetExternalContainerUI() : nullptr;
	
	if (ExistingUI && ExistingUI->GetTargetContainer() == SlotContainer){
		return false;
	}

	// 열 수 없는 대상이면 기존 창을 유지한다.
	if (!SlotContainer->ContainerUIClass){
		OnCauldronInteracted.Broadcast();
		return false;
	}

	// 다른 컨테이너 창은 실제 종료한 뒤 새 창을 연다.
	if (ExistingUI && !ExistingUI->HandleEscape()){
		OnCauldronInteracted.Broadcast();
		return false;
	}
	
	UCPContainerMainWidget* Widget = CreateWidget<UCPContainerMainWidget>(PC, SlotContainer->ContainerUIClass);
	if (!Widget){
		OnCauldronInteracted.Broadcast();
		return false;
	}

	Widget->AddToViewport(20);
	Widget->BindContainer(SlotContainer);
	Widget->ShowContainerUI();
	
	OnCauldronInteracted.Broadcast();
	return true;
}

bool UCPCauldronComponent::CanInteract(AActor* Interactor) const
{
	// 슬롯 UI 방식에서는 빈 가마솥도 F키로 UI를 열 수 있어야 한다
	if (bUseSlotUI) return true;
	return IngredientInstances.Num() > 0;
}

TArray<FGameplayTag> UCPCauldronComponent::GetEffectTags() const
{
	return IngredientTags;
}

TArray<FCPItemInstance> UCPCauldronComponent::GetIngredientInstance() const
{
	return IngredientInstances;
}

FCPCauldronSaveData UCPCauldronComponent::GetSaveData() const
{
	FCPCauldronSaveData SaveData;
	SaveData.IngredientInstances = IngredientInstances;
	SaveData.IngredientTags = IngredientTags;
	SaveData.CombinedTags = CombinedTags;
	
	const AActor* Owner = GetOwner();
	const UCPLabContainerComponent* SlotContainer = Owner ? Owner->FindComponentByClass<UCPLabContainerComponent>() : nullptr;
	if (SlotContainer){
		SaveData.SlotCount = SlotContainer->MaxSlots;
	}
	
	return SaveData;
}

void UCPCauldronComponent::LoadSaveData(const FCPCauldronSaveData& InSaveData)
{
	IngredientInstances = InSaveData.IngredientInstances;
	IngredientTags = InSaveData.IngredientTags;
	CombinedTags = InSaveData.CombinedTags;
	
	if (InSaveData.SlotCount != INDEX_NONE){
		AActor* Owner = GetOwner();
		UCPLabContainerComponent* SlotContainer = Owner ? Owner->FindComponentByClass<UCPLabContainerComponent>() : nullptr;
		if (SlotContainer){
			SlotContainer->SetMaxSlots(InSaveData.SlotCount);
		}
	}
	
	InteractionPrompt = IngredientInstances.IsEmpty() ? FText::FromString(TEXT("재료를 넣어주세요")) : FText::FromString(TEXT("포션 만들기"));
	RefreshUI();
	OnEffectsChanged.Broadcast();
}

bool UCPCauldronComponent::CreatePotion()
{
	return CreatePotionInternal(1);
}

bool UCPCauldronComponent::CreatePotionInternal(int32 CraftMultiplier)
{
	ACPLabGameMode* LabGameMode = Cast<ACPLabGameMode>(UGameplayStatics::GetGameMode(this));
	if (!LabGameMode) return false;
	// 재료가 없으면 생성하지 않음 (BP의 중복 호출로 빈 효과 조합이 도감에 기록되는 것 방지)
	if (IngredientInstances.IsEmpty()) return false;

	const int32 PotionCount = IngredientInstances.Num() * FMath::Max(1, CraftMultiplier);
	const TArray<FGameplayTag> EffectTags = GetEffectTags();
	const FTransform SpawnTransform = MakePotionTransform();
	
	// 매 포션마다 무작위 방향 적용
	UWorld* SpawnWorld = GetWorld();
	if (PotionSpawnDelay > 0.f && SpawnWorld){
		// 이펙트가 먼저 재생된 뒤 포션이 나오도록 지연 생성
		FTimerHandle SpawnTimerHandle;
		SpawnWorld->GetTimerManager().SetTimer(SpawnTimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this, EffectTags, SpawnTransform, PotionCount]()
			{
				ACPLabGameMode* DelayedGameMode = Cast<ACPLabGameMode>(UGameplayStatics::GetGameMode(this));
				if (!DelayedGameMode) return;
				for (int32 idx = 0; idx < PotionCount; ++idx){
					if (!DelayedGameMode->CreatePotion(EffectTags, SpawnTransform, MakeSpawnImpulse())) return;
				}
			}),
			PotionSpawnDelay, false);
	}else{
		for (int32 idx = 0; idx < PotionCount; ++idx){
			if (!LabGameMode->CreatePotion(EffectTags, SpawnTransform, MakeSpawnImpulse())) return false;
		}
	}
	
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UCPCodexSubsystem* CodexSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPCodexSubsystem>() : nullptr;
	
	if (CodexSubsystem)
	{
		// 태그 발견 즉시 기록, 알림은 포션이 튀어나오는 시점에
		const TArray<FGameplayTag> NewTags = CodexSubsystem->DiscoverTags(CombinedTags, false);
		
		// 제작 조합 기록은 유지
		CodexSubsystem->RecordPotion(EffectTags);
		
		// 포션이 튀어나오는 시점(PotionSpawnDelay 후)에 도감 알림
		if (NewTags.Num() > 0)
		{
			if (PotionSpawnDelay > 0.f && World){
				TWeakObjectPtr<UCPCodexSubsystem> WeakCodex = CodexSubsystem;
				FTimerHandle NotifyTimerHandle;
				World->GetTimerManager().SetTimer(NotifyTimerHandle,
					FTimerDelegate::CreateWeakLambda(this, [WeakCodex, NewTags]()
					{
						if (WeakCodex.IsValid()){
							WeakCodex->OnCodexTagsDiscovered.Broadcast(NewTags);
						}
					}),
					PotionSpawnDelay, false);
			}else{
				CodexSubsystem->OnCodexTagsDiscovered.Broadcast(NewTags);
			}
		}
		
	}
	
	IngredientInstances.Reset();
	IngredientTags.Reset();
	CombinedTags.Reset();
	
	InteractionPrompt = IngredientInstances.IsEmpty() ? FText::FromString(TEXT("재료를 넣어주세요")) : FText::FromString(TEXT("포션 만들기"));
	RefreshUI();
	OnEffectsChanged.Broadcast();
	return true;
}

bool UCPCauldronComponent::CreatePotionFromSlots(UCPItemContainerComponent* SlotContainer)
{
	return CreatePotionFromSlotsInternal(SlotContainer, 1);
}

bool UCPCauldronComponent::CreatePotionFromSlotsInternal(UCPItemContainerComponent* SlotContainer, int32 CraftMultiplier)
{

	if (!SlotContainer || SlotContainer->GetContainerItems().IsEmpty()) return false;

	IngredientInstances.Reset();
	IngredientTags.Reset();
	CombinedTags.Reset();

	AddIngredientsFromSlots(SlotContainer);

	if (!CreatePotionInternal(CraftMultiplier)){
		// 실패 시 슬롯 재료는 유지 (재료 손실 방지)
		IngredientInstances.Reset();
		IngredientTags.Reset();
		CombinedTags.Reset();
		return false;
	}

	SlotContainer->ResetContainerItems();
	OnCauldronPotionCreated.Broadcast();
	return true;
}

TMap<FName, int32> UCPCauldronComponent::GetSlotIngredientNeeds(const UCPItemContainerComponent* SlotContainer) const
{
	TMap<FName, int32> Needs;
	if (!SlotContainer) return Needs;

	for (const FContainerItem& Item : SlotContainer->GetContainerItems()){
		if (Item.Instance.SourceItemData && Item.Stacked > 0){
			Needs.FindOrAdd(Item.Instance.SourceItemData->GetFName()) += Item.Stacked;
		}
	}
	return Needs;
}

int32 UCPCauldronComponent::GetMaxCraftCount(const UCPItemContainerComponent* SlotContainer, const UCPItemContainerComponent* Inventory) const
{
	const TMap<FName, int32> Needs = GetSlotIngredientNeeds(SlotContainer);
	if (Needs.IsEmpty()) return 0;

	// 슬롯의 재료로 1배치는 항상 가능, 추가 배치는 인벤토리 보유량으로 결정
	int32 MaxCount = FMath::Max(1, MaxCraftCount);
	if (!Inventory) return 1;

	const TMap<FName, int32> InventoryCounts = Inventory->GetItemCountsByID();
	for (const TPair<FName, int32>& Need : Needs){
		const int32* Owned = InventoryCounts.Find(Need.Key);
		const int32 ExtraBatches = Owned ? (*Owned / Need.Value) : 0;
		MaxCount = FMath::Min(MaxCount, 1 + ExtraBatches);
	}
	return MaxCount;
}

bool UCPCauldronComponent::CreatePotionBatchFromSlots(UCPItemContainerComponent* SlotContainer, UCPItemContainerComponent* Inventory, int32 CraftCount)
{
	const int32 MaxCount = GetMaxCraftCount(SlotContainer, Inventory);
	if (MaxCount <= 0) return false;

	const int32 FinalCount = FMath::Clamp(CraftCount, 1, MaxCount);

	// 차감할 재료 목록은 제작 전에 계산 (제작 성공 시 슬롯이 비워지므로)
	const TMap<FName, int32> Needs = GetSlotIngredientNeeds(SlotContainer);

	// 실패 시 인벤토리는 건드리지 않음
	if (!CreatePotionFromSlotsInternal(SlotContainer, FinalCount)) return false;

	if (FinalCount > 1 && Inventory){
		for (const TPair<FName, int32>& Need : Needs){
			Inventory->RemoveItemByID(Need.Key, Need.Value * (FinalCount - 1));
		}
	}
	return true;
}

void UCPCauldronComponent::ReturnSlotItemsToInventory(UCPItemContainerComponent* SlotContainer, UCPItemContainerComponent* Inventory)
{
	if (!SlotContainer || !Inventory) return;

	// RemoveItemFromContainer가 배열을 수정하므로 복사본으로 순회
	const TArray<FContainerItem> ItemsCopy = SlotContainer->GetContainerItems();
	for (const FContainerItem& Item : ItemsCopy){
		const int32 Leftover = Inventory->TryGetItemFromInstance(Item.Instance, Item.Stacked);
		const int32 Moved = Item.Stacked - Leftover;
		if (Moved > 0){
			SlotContainer->RemoveItemFromContainer(Item.GridIndex, Moved);
		}
	}
}

bool UCPCauldronComponent::GetExpectedPotionFromSlots(UCPItemContainerComponent* SlotContainer, FCPItemInstance& OutPotion, int32& OutCount)
{
	OutPotion = FCPItemInstance();
	OutCount = 0;
	if (!SlotContainer || SlotContainer->GetContainerItems().IsEmpty()) return false;

	ACPLabGameMode* LabGameMode = Cast<ACPLabGameMode>(UGameplayStatics::GetGameMode(this));
	UCPForageableItemData* PotionData = LabGameMode ? LabGameMode->GetPotionItemData() : nullptr;
	if (!PotionData) return false;

	// 기존 상태 백업 후 CreatePotionFromSlots와 동일한 순서로 시뮬레이션
	const TArray<FCPItemInstance> SavedInstances = IngredientInstances;
	const TArray<FGameplayTag> SavedTags = IngredientTags;
	const TArray<FGameplayTag> SavedCombined = CombinedTags;
	IngredientInstances.Reset();
	IngredientTags.Reset();
	CombinedTags.Reset();

	AddIngredientsFromSlots(SlotContainer);

	OutCount = IngredientInstances.Num();
	TArray<FGameplayTag> ResultTags = IngredientTags;

	// 상태 복원
	IngredientInstances = SavedInstances;
	IngredientTags = SavedTags;
	CombinedTags = SavedCombined;

	if (OutCount <= 0) return false;

	// LabGameMode::CreatePotion과 동일한 사전 순 정렬
	ResultTags.Sort([](const FGameplayTag& A, const FGameplayTag& B){ return A.ToString() < B.ToString(); });
	OutPotion.SourceItemData = PotionData;
	OutPotion.CurrentEffects = ResultTags;
	return true;
}

void UCPCauldronComponent::AddIngredientsFromSlots(const UCPItemContainerComponent* SlotContainer)
{
	if (!SlotContainer) return;

	// 태그 조합은 투입 순서에 영향을 받으므로 슬롯 순서(GridIndex)대로 투입
	TArray<FContainerItem> SortedItems = SlotContainer->GetContainerItems();
	SortedItems.Sort([](const FContainerItem& A, const FContainerItem& B){ return A.GridIndex < B.GridIndex; });
	for (const FContainerItem& Item : SortedItems){
		for (int32 Count = 0; Count < Item.Stacked; ++Count){
			AddIngredientInstance(Item.Instance);
		}
	}
}

void UCPCauldronComponent::AddIngredientInstance(const FCPItemInstance& Ingredient)
{
	if (!Ingredient.IsValid()) return;

	IngredientInstances.Add(Ingredient);
	if (Ingredient.SourceItemData && !Ingredient.SourceItemData->TagAxes.IsEmpty()){
		const FGameplayTag IngredientTag = Ingredient.SourceItemData->TagAxes[0];
		static const FGameplayTag ResetTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Reset"));

		if (IngredientTag.IsValid()){
			if (IngredientTag == ResetTag){
				IngredientTags.Reset();
			}else{
				IngredientTags.Remove(ResetTag);
			}

			if (!IngredientTags.Contains(IngredientTag)){
				IngredientTags.Add(IngredientTag);
				ResolveTagCombinations(IngredientTags.Num() - 1);
			}
		}
	}
}

bool UCPCauldronComponent::CanAcceptProp(const ACPAlchemyProp* Prop) const
{
	if (!IsValid(Prop) || MaxSlotCount <= 0 || IngredientInstances.Num() >= MaxSlotCount) return false;

	const FCPItemInstance& Ingredient = Prop->GetWorkingIngredient();
	return Ingredient.IsValid() && Ingredient.CurrentEffects.IsEmpty();
}

void UCPCauldronComponent::ResolveTagCombinations(int32 NewTagIndex)
{
	// 새로운 태그 or 조합 태그로 첫번째 Tag 까지 탐색
	while (NewTagIndex > 0 && IngredientTags.IsValidIndex(NewTagIndex)){
		const FGameplayTag NewTag = IngredientTags[NewTagIndex];
		const FCPTagDefinitionRow* NewTagRow = nullptr;
		if (!FindTagDefinitionRow(NewTag, NewTagRow) || !NewTagRow) break;
		
		bool bCombined = false;
		
		// 뒤부터 첫번째 Tag 까지 순회
		for (int32 CandidateIndex = NewTagIndex - 1; CandidateIndex >= 0; --CandidateIndex){
			const FGameplayTag CandidateTag = IngredientTags[CandidateIndex];
			
			// 새로운 태그와 CandidateIndex의 태그가 조합 가능한 조합이 있는지 확인
			for (const FCPTagCombinationEntry& Combination : NewTagRow->Combinations){
				if (Combination.OtherTag != CandidateTag || !Combination.ResultTag.IsValid()) continue;
				
				const FGameplayTag ResultTag = Combination.ResultTag;
				
				CombinedTags.AddUnique(ResultTag);
				
				// 조합 태그 제거
				IngredientTags.RemoveAt(NewTagIndex);
				IngredientTags.RemoveAt(CandidateIndex);
			
				// 동일한 태그가 있을 경우 제외
				if (!IngredientTags.Contains(ResultTag)){
					IngredientTags.Add(ResultTag);
					NewTagIndex = IngredientTags.Num() - 1;
					bCombined = true;
				}
				break;
			}
			if (bCombined) break;
		}
		if (!bCombined) break;
	}
}

bool UCPCauldronComponent::FindTagDefinitionRow(const FGameplayTag& Tag, const FCPTagDefinitionRow*& OutRow) const
{
	OutRow = nullptr;
	if (!Tag.IsValid()) return false;
	
	const UCPDTSettings* DTSettings = GetDefault<UCPDTSettings>();
	if (!DTSettings) return false;
	
	UDataTable* TagDefinitionTable = DTSettings->TagDefinitionTable.LoadSynchronous();
	if (!TagDefinitionTable) return false;
	
	TArray<FCPTagDefinitionRow*> Rows;
	TagDefinitionTable->GetAllRows<FCPTagDefinitionRow>(TEXT("CauldronTagDefinition"), Rows);
	
	for (const FCPTagDefinitionRow* Row : Rows){
		if (Row && Row->Tag == Tag){
			OutRow = Row;
			return true;
		}
	}
	
	return false;
}

FTransform UCPCauldronComponent::MakePotionTransform() const
{
	if (!BoundIngredientTrigger) return FTransform::Identity;
	
	FTransform SpawnTransform = BoundIngredientTrigger->GetComponentTransform();
	FVector SpawnLocation = BoundIngredientTrigger->Bounds.Origin;
	SpawnLocation.Z += BoundIngredientTrigger->Bounds.BoxExtent.Z;
	
	SpawnTransform.SetLocation(SpawnLocation);
	SpawnTransform.SetScale3D(FVector::OneVector);
	return SpawnTransform;
}

FVector UCPCauldronComponent::MakeSpawnImpulse() const
{
	const float RandomAngle = FMath::RandRange(0.f, 2.f * PI);
	const float RandomStrength = FMath::RandRange(RandomImpulseMin, RandomImpulseMax);
	
	const FVector RandomHorizontalImpulse(
		FMath::Cos(RandomAngle) * RandomStrength, 
		FMath::Sin(RandomAngle) * RandomStrength, 
		0.f
	);
	
	return FVector::UpVector * UpImpulse + RandomHorizontalImpulse;
}

void UCPCauldronComponent::HandleIngredientOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComponent,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	// 슬롯 UI 방식에서는 투척 재료를 받지 않는다
	if (bUseSlotUI) return;
	ACPAlchemyProp* IngredientProp = Cast<ACPAlchemyProp>(OtherActor);
	if (!CanAcceptProp(IngredientProp)) return;

	const FCPItemInstance Ingredient = IngredientProp->GetWorkingIngredient();
	
	// Slot에 넣고, Destroy
	IngredientInstances.Add(Ingredient);
	if (Ingredient.SourceItemData && !Ingredient.SourceItemData->TagAxes.IsEmpty()){
		const FGameplayTag IngredientTag = Ingredient.SourceItemData->TagAxes[0];
		static const FGameplayTag ResetTag = FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Reset"));
		
		if (IngredientTag.IsValid()){
			// Reset은 다른 Tag와 같이 존재하지 않음
			if (IngredientTag == ResetTag){
				IngredientTags.Reset();
			}else{
				IngredientTags.Remove(ResetTag);
			}
			
			if (!IngredientTags.Contains(IngredientTag)){
				IngredientTags.Add(IngredientTag);
				ResolveTagCombinations(IngredientTags.Num() - 1);
			}
		}
	}
	IngredientProp->SetActorEnableCollision(false);
	IngredientProp->Destroy();
	
	InteractionPrompt = IngredientInstances.IsEmpty() ? FText::FromString(TEXT("재료를 넣어주세요")) : FText::FromString(TEXT("포션 만들기"));
	RefreshUI();
	OnEffectsChanged.Broadcast();
}
