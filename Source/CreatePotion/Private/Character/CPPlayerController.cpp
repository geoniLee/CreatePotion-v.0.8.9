// CPPlayerController.cpp

#include "Character/CPPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"

#include "CreatePotion.h"   // 로그용 헤더
#include "Character/CPCarryComponent.h"
#include "Character/CPToolHarvestComponent.h"
#include "Resource/Component/CPHarvestComponent.h"
#include "Components/CPItemContainerComponent.h"
#include "Components/CPInventoryComponent.h"
#include "Components/CPHandItemContainerComponent.h"
#include "Components/CPDropContainerComponent.h"

#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "UI/Widgets/Common/Container/CPContainerGridWidget.h"
#include "UI/Widgets/Common/Container/CPHandHeldItemWidget.h"
#include "UI/Widgets/Common/Container/CPItemWheelWidget.h"
#include "UI/Widgets/Common/Container/CPItemDetailPopupWidget.h"
#include "UI/Widgets/Common/Container/CPDropZoneWidget.h"

//디버그용 포션 Spawn 용 include
#include "GameInstance/Subsystem/CPSaveSubsystem.h"
#include "Lab/Actor/CPPotionActor.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/KeyGuide/CPThrowKeyGuideWidget.h"

// InputProcessor
#include "AbilitySystemComponent.h"
#include "Character/CPInteractionComponent.h"
#include "Interaction/CPInteractionInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void ACPPlayerController::BlockPlayerActions()
{
	if (bActionBlocked) return;
	bActionBlocked = true;
	
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn) return;
	
	ControlledPawn->ConsumeMovementInputVector();
	
	if (ACharacter* CPPlayer = Cast<ACharacter>(ControlledPawn)){
		if (UCharacterMovementComponent* Movement = CPPlayer->GetCharacterMovement()){
			Movement->StopMovementImmediately();
		}
	}
	
	if (UCPInteractionComponent* Interaction = ControlledPawn->FindComponentByClass<UCPInteractionComponent>()){
		Interaction->AddInteractionBlock(this);
	}
	
	// UI를 열기 전에 시작된 조준을 종료한다.
	if (UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ControlledPawn)){
		FGameplayTagContainer AimTags;
		AimTags.AddTag(FGameplayTag::RequestGameplayTag("Ability.Carry.Aim"));
		ASC->CancelAbilities(&AimTags);
	}
}

void ACPPlayerController::UnblockPlayerActions()
{
	if (!bActionBlocked) return;
	if (APawn* ControlledPawn = GetPawn()){
		if (UCPInteractionComponent* Interaction = ControlledPawn->FindComponentByClass<UCPInteractionComponent>()){
			Interaction->RemoveInteractionBlock(this);
		}
	}
	
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	
	bActionBlocked = false;
}

void ACPPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	InitKeyGuideWidget();
	
	if (IsLocalPlayerController() && FSlateApplication::IsInitialized())
	{
		InteractionInputProcessor = MakeShared<FCPInteractionInputProcessor>(this);
		
		if (!FSlateApplication::Get().RegisterInputPreProcessor(InteractionInputProcessor, 0))
		{
			InteractionInputProcessor.Reset();
			UE_LOG(LogTemp, Error, TEXT("Could not register harvest input processor."));
		}
	}
}

void ACPPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController()){
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())){
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts){
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			if (IMC_PotionWheel){
				Subsystem->AddMappingContext(IMC_PotionWheel, 10);
			}
		}
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent)){
		if (IA_ScrollItem){
			EIC->BindAction(IA_ScrollItem, ETriggerEvent::Triggered, this, &ACPPlayerController::OnItemWheelScroll);
		}

		if (IA_CarryHeldProp){
			EIC->BindActionValueLambda(IA_CarryHeldProp, ETriggerEvent::Started, [this](const FInputActionValue&)
			{
				OnCarryHeldProp();
			});
		}
	}
}

#pragma region CarryProp
void ACPPlayerController::UpdatePotionHighlight()
{
	if (!CachedInventoryComponent) return;

	UCPContainerMainWidget* InventoryUI = CachedInventoryComponent->GetInventoryUIInstance();
	if (!InventoryUI) return;

	int32 HighlightIndex = -1;
	
	APawn* ControlledPawn = GetPawn();
	const UCPCarryComponent* Carry = ControlledPawn ? ControlledPawn->FindComponentByClass<UCPCarryComponent>() : nullptr;
	UCPItemContainerComponent* SourceContainer = nullptr;
	int32 SourceIndex = INDEX_NONE;
	if (Carry && Carry->FindHeldItemSource(SourceContainer, SourceIndex)
		&& SourceContainer == CachedInventoryComponent){
		HighlightIndex = SourceIndex;
	}

	InventoryUI->SetHighlightedGridIndex(HighlightIndex);
}

void ACPPlayerController::HandleFocusedPotionChanged(int32 GridIndex)
{
	UpdatePotionHighlight();
}
#pragma endregion

#pragma region PotionWheel
void ACPPlayerController::OnItemWheelScroll(const FInputActionValue& Value)
{
	if (bActionBlocked || !ItemWheelWidgetInstance) return;
	bool bIsHoldingSomething = false;
	if (APawn* ControlledPawn = GetPawn()){
		if (UCPCarryComponent* CarryComponent = ControlledPawn->FindComponentByClass<UCPCarryComponent>()){
			bIsHoldingSomething = CarryComponent->HasHeldProp();
		}
	}

	// 아무것도 안 들고 있으면 휠을 넘기지 않고 현재 포커스 중인(=마지막으로 사용한) 포션을 장착
	if (!bIsHoldingSomething){
		int32 FocusedGridIndex;
		if (ItemWheelWidgetInstance->GetFocusedPotionGridIndex(FocusedGridIndex)){
			ItemWheelWidgetInstance->ShowCurrentFocus();
			EquipItemAtGridIndex(FocusedGridIndex);
		}
		return;
	}

	int32 TargetGridIndex;
	// 슬라이드 진행 중이거나 포션이 없으면 아무 것도 안 함
	if (!ItemWheelWidgetInstance->TryScrollAndPickNextFocus(Value.Get<float>(), TargetGridIndex)) return;

	EquipItemAtGridIndex(TargetGridIndex);
}

void ACPPlayerController::EquipItemAtGridIndex(int32 GridIndex)
{
	if (!CachedInventoryComponent) return;

	const FContainerItem* FoundItem = CachedInventoryComponent->GetContainerItems().FindByPredicate(
		[GridIndex](const FContainerItem& It) { return It.GridIndex == GridIndex; });

	if (!FoundItem || !FoundItem->Instance.SourceItemData) return;

	UWorld* World = GetWorld();
	APawn* ControlledPawn = GetPawn();
	if (!World || !ControlledPawn) return;

	UCPCarryComponent* CarryComponent = ControlledPawn->FindComponentByClass<UCPCarryComponent>();
	if (!CarryComponent) return;

	UCPForageableItemData* PotionData = FoundItem->Instance.SourceItemData;
	UClass* PotionActorClass = PotionData->AlchemyPropClass.LoadSynchronous();
	if (!PotionActorClass) return;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACPPotionActor* Potion = World->SpawnActor<ACPPotionActor>(
		PotionActorClass, CarryComponent->GetComponentTransform(), SpawnParameters);
	if (!Potion) return;

	Potion->InitializeFromItemData(PotionData, FoundItem->Instance.CurrentEffects);
	
	// 도구를 해제하기 전에 새 포션의 부착 가능 여부를 확인한다.
	if (!CarryComponent->HasHeldProp() && !CarryComponent->CanAttachProp(Potion)){
		Potion->Destroy();
		return;
	}
	
	if (!OnCarryHeldProp()){
		Potion->Destroy();
		return;
	}
	
	if (!CarryComponent->AttachProp(Potion, GridIndex)){
		Potion->Destroy();
	}
}
#pragma endregion

// TODO[Container] : 추후 멀티플레이 확장시 Dedicated Server 환경에서 Client들은 실행이 되지 않음
void ACPPlayerController::SetPawn(APawn* InPawn)
{
	if (GetPawn() != InPawn && InteractionInputProcessor.IsValid())
		InteractionInputProcessor->CancelCapture();
	
	Super::SetPawn(InPawn);

	if (InPawn)
	{
		if (UGameInstance* GI = GetGameInstance()){
			if (UCPSaveSubsystem* SaveSubsystem = GI->GetSubsystem<UCPSaveSubsystem>()){
				SaveSubsystem->ApplyLoadPlayerTransform(InPawn);
			}
		}
		// 폰에 성공적으로 빙의되었을 때, 한 번만 찾아서 캐싱
		CachedInventoryComponent = InPawn->FindComponentByClass<UCPInventoryComponent>();
		LeftClickPickedContainer = InPawn->FindComponentByClass<UCPHandItemContainerComponent>();
		DropContainer = InPawn->FindComponentByClass<UCPDropContainerComponent>();

		// TODO[Container] : 레벨 전환시 자동 수거 기능을 구현하려면
		// 레벨에 배치된 별도의 Actor(또는 GameMode, GameState 등 레벨 단위로 바뀌는 객체)에 구현해야함
		if (ItemWheelWidgetClass && !ItemWheelWidgetInstance)
		{
			ItemWheelWidgetInstance = CreateWidget<UCPItemWheelWidget>(this, ItemWheelWidgetClass);
			if (ItemWheelWidgetInstance)
			{
				ItemWheelWidgetInstance->AddToViewport(-2);	// Visibility가 HitTestInvisible이라 영향 x
				ItemWheelWidgetInstance->BindInventory(CachedInventoryComponent);

				ItemWheelWidgetInstance->OnFocusedPotionChanged.AddUObject(this, &ACPPlayerController::HandleFocusedPotionChanged);
				ItemWheelWidgetInstance->BroadcastFocusedPotion();	// 최초 상태 Broadcast
			}
		}

		if (LeftClickPickedContainer && HandHeldItemWidgetClass && !HandHeldItemWidgetInstance)
		{
			HandHeldItemWidgetInstance = CreateWidget<UCPHandHeldItemWidget>(this, HandHeldItemWidgetClass);
			if (HandHeldItemWidgetInstance)
			{
				HandHeldItemWidgetInstance->AddToViewport(100); // 다른 UI보다 항상 위에 그려지도록
				HandHeldItemWidgetInstance->TryBindHandContainer(LeftClickPickedContainer);
			}
		}

		if (DropZoneWidgetClass && !DropZoneWidgetInstance)
		{
			DropZoneWidgetInstance = CreateWidget<UCPDropZoneWidget>(this, DropZoneWidgetClass);
			if (DropZoneWidgetInstance)
			{
				DropZoneWidgetInstance->OwnerContainer = DropContainer;
				DropZoneWidgetInstance->SlotGridIndex = 0;
				DropZoneWidgetInstance->AddToViewport(-1);	
			}
		}

		if (UCPCarryComponent* CarryComponent = InPawn->FindComponentByClass<UCPCarryComponent>())
		{
			CarryComponent->OnHeldPropChanged.AddUniqueDynamic(this, &ACPPlayerController::HandleHeldPropChanged);
		}
		
		
	}
	else
	{
		// 캐릭터가 사망하거나 빙의가 해제되면 nullptr로 안전하게 초기화
		CachedInventoryComponent = nullptr;
		LeftClickPickedContainer = nullptr;
	}
}

void ACPPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (InteractionInputProcessor.IsValid())
	{
		InteractionInputProcessor->CancelCapture();
		
		if (FSlateApplication::IsInitialized())
			FSlateApplication::Get().UnregisterInputPreProcessor(InteractionInputProcessor);
		
		InteractionInputProcessor.Reset();
	}
	
	Super::EndPlay(EndPlayReason);
}

#pragma region Container
bool ACPPlayerController::OnCarryHeldProp()
{
    if (bActionBlocked) return false;
	
    APawn* ControlledPawn = GetPawn();
    if (!ControlledPawn) return false;

    UCPToolHarvestComponent* Tool = ControlledPawn->FindComponentByClass<UCPToolHarvestComponent>();
    if (Tool && Tool->HasEquippedTool()){
        Tool->UnequipTool();
        return true;
    }
	
	UCPCarryComponent* Carry = ControlledPawn->FindComponentByClass<UCPCarryComponent>();
	if (!Carry) return false;
	if (!Carry->HasHeldProp()) return true;
	
	return Carry->ConsumeHeldPropToInventory(CachedInventoryComponent);
}

void ACPPlayerController::UpdateSlotPlace(int32 DestinationGridIndex, const FCPItemInstance& PlacedInstance)
{
	APawn* ControlledPawn = GetPawn();
	UCPCarryComponent* Carry = ControlledPawn ? ControlledPawn->FindComponentByClass<UCPCarryComponent>() : nullptr;
	if (Carry && Carry->UpdateSlotPlace(DestinationGridIndex, PlacedInstance)){
		UpdatePotionHighlight();
	}
}

#pragma endregion

#pragma region DetailWidget

UCPItemDetailPopupWidget* ACPPlayerController::GetOrCreateItemDetailPopup()
{
	if (!IsValid(ItemDetailPopupInstance) && ItemDetailPopupWidgetClass)
	{
		ItemDetailPopupInstance = CreateWidget<UCPItemDetailPopupWidget>(this, ItemDetailPopupWidgetClass);
		if (ItemDetailPopupInstance)
		{
			ItemDetailPopupInstance->AddToViewport(150);
		}
	}
	return ItemDetailPopupInstance;
}

#pragma endregion

void ACPPlayerController::InitKeyGuideWidget()
{
	// 키 가이드 위젯 생성 후 Visibility Collapsed로 설정
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	if (!UISettings) return;

	ThrowKeyGuideWidgetClass = UISettings->ThrowKeyGuideWidgetClass.LoadSynchronous();
	if (!IsValid(ThrowKeyGuideWidgetClass)) return;
	
	ThrowKeyGuideWidget = Cast<UCPThrowKeyGuideWidget>(CreateWidget(this, ThrowKeyGuideWidgetClass));
	UE_LOG(LogTemp, Log, TEXT("[KeyGuide] Created = %s"), *GetNameSafe(ThrowKeyGuideWidget));
	
	if (!IsValid(ThrowKeyGuideWidget)) return;
	
	ThrowKeyGuideWidget->AddToViewport();
	ThrowKeyGuideWidget->HideWidget();
}

void ACPPlayerController::HandleHeldPropChanged(ACPThrowablePropBase* HeldProp)
{
	UpdatePotionHighlight();

	// 아이템 장착 중 키 가이드 UI 보여주기
	if (IsValid(HeldProp) && IsValid(ThrowKeyGuideWidget)){
		ThrowKeyGuideWidget->ShowWidget();			
	}
	// 미장착 시 UI 끄기
	else if (IsValid(ThrowKeyGuideWidget)){
		ThrowKeyGuideWidget->HideWidget();	
	}
}

#pragma region DebugPotionHotkeys
void ACPPlayerController::TestPotion(FName Effect)
{
#if !UE_BUILD_SHIPPING
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Potion.Effect.")) + Effect.ToString()), false);
	if (Tag.IsValid()) SpawnDebugPotion({Tag});
#endif
}

void ACPPlayerController::SpawnDebugPotion(const TArray<FGameplayTag>& EffectTags)
{
	UWorld* World = GetWorld();
	APawn* ControlledPawn = GetPawn();

	if (!World || !ControlledPawn || !DebugPotionData) return;

	UCPCarryComponent* CarryComponent = ControlledPawn->FindComponentByClass<UCPCarryComponent>();
	if (!CarryComponent || CarryComponent->HasHeldProp()) return;

	UClass* PotionActorClass = DebugPotionData->AlchemyPropClass.LoadSynchronous();
	if (!PotionActorClass) return;

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACPPotionActor* Potion = World->SpawnActor<ACPPotionActor>(PotionActorClass, CarryComponent->GetComponentTransform(), SpawnParameters);
	if (!Potion) return;
	
	Potion->InitializeFromItemData(DebugPotionData, EffectTags);
	if (!CarryComponent->AttachProp(Potion)){
		Potion->Destroy();
	}
}
#pragma endregion
