// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Lab/CPCauldronMainWidget.h"

#include "Components/Button.h"
#include "Components/CPInventoryComponent.h"
#include "Components/CPItemContainerComponent.h"
#include "Character/CPPlayerController.h"
#include "Lab/Component/Interact/CPCauldronComponent.h"
#include "UI/Widgets/Common/Container/CPItemSlotWidget.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "Engine/Texture2D.h"

void UCPCauldronMainWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (CreatePotionButton){
		CreatePotionButton->OnClicked.AddUniqueDynamic(this, &UCPCauldronMainWidget::OnCreatePotionButtonClicked);
	}

	// 가마솥 UI가 열릴 때 인벤토리도 함께 연다
	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	UCPInventoryComponent* Inventory = PC ? PC->CachedInventoryComponent : nullptr;
	UCPContainerMainWidget* InventoryUI = Inventory ? Inventory->GetInventoryUIInstance() : nullptr;
	if (InventoryUI && InventoryUI->GetVisibility() == ESlateVisibility::Collapsed){
		Inventory->OpenInventoryUI();
		bOpenedInventoryOnConstruct = true;
	}
}

void UCPCauldronMainWidget::BindContainer(UCPItemContainerComponent* InContainer)
{
	Super::BindContainer(InContainer);

	AActor* OwnerActor = InContainer ? InContainer->GetOwner() : nullptr;
	CauldronComponent = OwnerActor ? OwnerActor->FindComponentByClass<UCPCauldronComponent>() : nullptr;

	// Super::BindContainer의 UpdateUI는 CauldronComponent 캐싱 전에 호출되므로 여기서 한 번 더 갱신
	RefreshExpectedResult();
}

void UCPCauldronMainWidget::UpdateUI()
{
	Super::UpdateUI();
	RefreshExpectedResult();
}

void UCPCauldronMainWidget::RefreshExpectedResult()
{
	if (!ExpectedResultSlot) return;

	FCPItemInstance ExpectedPotion;
	int32 ExpectedCount = 0;
	if (CauldronComponent && TargetContainer
		&& CauldronComponent->GetExpectedPotionFromSlots(TargetContainer, ExpectedPotion, ExpectedCount)){
		FContainerItem PreviewItem;
		PreviewItem.Instance = ExpectedPotion;
		PreviewItem.Stacked = ExpectedCount;
		PreviewItem.GridIndex = -1;
		ExpectedResultSlot->UpdateSlot(PreviewItem);

		// 처음 만드는 조합이면 실루엣으로 표시
		const UGameInstance* GameInstance = GetGameInstance();
		const UCPCodexSubsystem* CodexSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPCodexSubsystem>() : nullptr;
		const bool bKnown = CodexSubsystem && CodexSubsystem->IsPotionKnown(ExpectedPotion.CurrentEffects);
		if (!bKnown){
			ExpectedResultSlot->SetUnknownSilhouette(true, UnknownPotionTexture.LoadSynchronous());
		}
	}else{
		ExpectedResultSlot->ClearSlot();
	}
}

void UCPCauldronMainWidget::OnCreatePotionButtonClicked()
{
	OnCreatePotionClicked();
}

void UCPCauldronMainWidget::OnCreatePotionClicked_Implementation()
{
	bool bSuccess = false;
	if (CauldronComponent && TargetContainer){
		bSuccess = CauldronComponent->CreatePotionFromSlots(TargetContainer);
	}
	OnCreatePotionFinished.Broadcast(bSuccess);

	// 제작 성공 시 가마솥 UI와 인벤토리 UI를 모두 닫는다
	if (bSuccess){
		ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
		if (PC){
			// 가마솥 UI 닫기 (NativeDestruct에서 남은 재료 반환 처리)
			PC->CloseExternalContainerUI();

			// 인벤토리는 가마솥이 열었는지와 관계없이 닫는다
			if (PC->CachedInventoryComponent){
				PC->CachedInventoryComponent->CloseInventoryUI();
			}
		}
	}
}

void UCPCauldronMainWidget::NativeDestruct()
{
	// CloseExternalContainerUI에서 ReturnHeldItemToOrigin이 먼저 호출되므로
	// 손에 든 재료도 슬롯에 돌아온 뒤 여기서 인벤토리로 반환된다
	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (CauldronComponent && TargetContainer && PC && PC->CachedInventoryComponent){
		CauldronComponent->ReturnSlotItemsToInventory(TargetContainer, PC->CachedInventoryComponent);
	}

	// 가마솥 UI가 열었던 인벤토리라면 함께 닫는다
	if (bOpenedInventoryOnConstruct && PC && PC->CachedInventoryComponent){
		PC->CachedInventoryComponent->CloseInventoryUI();
	}
	bOpenedInventoryOnConstruct = false;

	Super::NativeDestruct();
}
