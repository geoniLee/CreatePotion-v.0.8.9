#include "NPC/Components/CPNPCComponent.h"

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
	
	// 같은 대상과 다시 상호작용하면 기존 창을 닫는다
	if (ExistingUI && ExistingUI->GetTargetContainer() == ShopContainer){
		return ExistingUI->HandleEscape();
	}
	
	if (!ShopContainer->ContainerUIClass) return false;
	if (ExistingUI && !ExistingUI->HandleEscape()) return false;
	
	UCPContainerMainWidget* Widget = CreateWidget<UCPContainerMainWidget>(PC, ShopContainer->ContainerUIClass);
	if (!Widget) return false;

	if (Inventory){
		Inventory->OpenInventoryUI();
	}
	
	Widget->AddToViewport(20);
	Widget->BindContainer(ShopContainer);
	Widget->ShowContainerUI();

	return true;

}