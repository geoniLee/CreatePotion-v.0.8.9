#include "NPC/Components/CPNPCComponent.h"

#include "Character/CPCarryComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPInventoryComponent.h"
#include "Data/NPC/CPNPCDataAsset.h"
#include "NPC/CPQuestNPC.h"
#include "NPC/CPShopNPC.h"
#include "NPC/Components/CPShopContainerComponent.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"

UCPNPCComponent::UCPNPCComponent()
{
	InteractionPrompt = FText::FromString(TEXT("대화하기"));
}

void UCPNPCComponent::BeginPlay()
{
	Super::BeginPlay();
	
	const ACPQuestNPC* OwnerNPC = Cast<ACPQuestNPC>(GetOwner());
	if (!IsValid(OwnerNPC)) return;
	
	const UCPNPCDataAsset* NPCData = OwnerNPC->GetNPCData();
	TargetName = NPCData && NPCData->NPCName != NAME_None ? NPCData->NPCName : OwnerNPC->GetFName();
}

void UCPNPCComponent::BeginFocus(AActor* Interactor)
{
	Super::BeginFocus(Interactor);
	
	ACPQuestNPC* OwnerNPC = Cast<ACPQuestNPC>(GetOwner());
	if (!IsValid(OwnerNPC)) return;
	
	OwnerNPC->SetFocused(true);
}

void UCPNPCComponent::EndFocus(AActor* Interactor)
{
	Super::EndFocus(Interactor);
	
	ACPQuestNPC* OwnerNPC = Cast<ACPQuestNPC>(GetOwner());
	if (!IsValid(OwnerNPC)) return;
	
	OwnerNPC->SetFocused(false);
}

bool UCPNPCComponent::TryInteract(AActor* Interactor)
{
	if (!Super::TryInteract(Interactor) || !IsValid(Interactor)) return false;

	AActor* Owner = GetOwner();
	if (!IsValid(Owner)) return false;

	ACPShopNPC* ShopNPC = Cast<ACPShopNPC>(Owner);
	if (!ShopNPC){
		ACPQuestNPC* QuestNPC = Cast<ACPQuestNPC>(Owner);
		if (!QuestNPC) return false;
		
		QuestNPC->StartDialogue(Interactor);
		return true;
	}
	
	APawn* InteractorPawn = Cast<APawn>(Interactor);
	if (!InteractorPawn) return false;
	
	ACPPlayerController* PC = Cast<ACPPlayerController>(InteractorPawn->GetController());
	if (!IsValid(PC)) return false;
	
	UCPShopContainerComponent* ShopContainer = ShopNPC->GetShopContainerComponent();
	if (!ShopContainer) return false;
	
	UCPInventoryComponent* Inventory = InteractorPawn->FindComponentByClass<UCPInventoryComponent>();
	UCPContainerMainWidget* InventoryUI = Inventory ? Inventory->GetInventoryUIInstance() : nullptr;
	UCPContainerMainWidget* ExistingUI = InventoryUI ? InventoryUI->GetExternalContainerUI() : nullptr;
	
	if (ExistingUI && ExistingUI->GetTargetContainer() == ShopContainer){
		return false;
	}
	
	if (!ShopContainer->ContainerUIClass) return false;
	if (ExistingUI && !ExistingUI->HandleEscape()) return false;
	
	UCPContainerMainWidget* Widget = CreateWidget<UCPContainerMainWidget>(PC, ShopContainer->ContainerUIClass);
	if (!Widget) return false;
	
	// UI가 열려 동작이 차단되기 전에 손에 든 Prop을 수납한다.
	UCPCarryComponent* Carry = InteractorPawn->FindComponentByClass<UCPCarryComponent>();
	if (Carry && Carry->HasHeldProp()){
		PC->OnCarryHeldProp(FInputActionValue());

		// 수납하지 못했으면 가마솥과 동일하게 내려놓는다.
		if (Carry->HasHeldProp()){
			Carry->ResetCarryState();
		}
	}
	
	if (Inventory){
		Inventory->OpenInventoryUI();
	}
	
	Widget->AddToViewport(20);
	Widget->BindContainer(ShopContainer);
	Widget->ShowContainerUI();

	return true;

}