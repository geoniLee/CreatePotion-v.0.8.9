#include "NPC/CPShopNPC.h"
#include "NPC/Components/CPNPCComponent.h"
#include "NPC/Components/CPShopContainerComponent.h" 
#include "Character/CPPlayerController.h"         
#include "Components/CPInventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"

ACPShopNPC::ACPShopNPC()
{
	PrimaryActorTick.bCanEverTick = false;

	NPCComponent = CreateDefaultSubobject<UCPNPCComponent>(TEXT("NPCComponent"));
	NPCComponent->SetupAttachment(RootComponent);

	ShopContainerComponent = CreateDefaultSubobject<UCPShopContainerComponent>(TEXT("ShopContainerComponent"));
}