// CPShopContainerComponent.cpp

#include "NPC/Components/CPShopContainerComponent.h"

#include "Character/CPToolHarvestComponent.h"
#include "GameInstance/Subsystem/CPToolProgressSubsystem.h"

FText FCPShopProduct::GetCostText(int32 Quantity) const
{
	FText CostText = FText::Format(FText::FromString(TEXT("{0} Gold")), FText::AsNumber(BuyPrice * Quantity));
		
	if (RequiredItemCount > 0 && RequiredItem){
		CostText = FText::Format(
			FText::FromString(TEXT("{0}\n{1} x {2}")), 
			CostText, RequiredItem->DisplayName, FText::AsNumber(RequiredItemCount * Quantity)
			);
	}
	return CostText;
}

UCPShopContainerComponent::UCPShopContainerComponent()
{
	ContainerType = EContainerType::Slot1D;
	MaxSlots = 20;
	TargetContext = EUITargetContext::Shop;
}

TArray<FCPShopProduct> UCPShopContainerComponent::GetProducts(AActor* Buyer) const
{
	TArray<FCPShopProduct> Products;
	
	for (const FContainerItem& Item : ContainerItems){
		FCPShopProduct Product;
		if (GetProduct(Item.GridIndex, ECPHarvestTool::None, Buyer, Product)){
			Products.Add(Product);
		}
	}
	
	UCPToolHarvestComponent* Tools = Buyer ? Buyer->FindComponentByClass<UCPToolHarvestComponent>() : nullptr;
	if (Tools){
		for (const FCPToolHarvestEquipment& Equipment : Tools->Tools){
			FCPShopProduct Product;
			if (GetProduct(INDEX_NONE, Equipment.Tool, Buyer, Product)){
				Products.Add(Product);
			}
		}
	}

	return Products;
}

bool UCPShopContainerComponent::GetProduct(int32 GridIndex, ECPHarvestTool Tool, AActor* Buyer,
	FCPShopProduct& OutProduct) const
{
	FCPShopProduct Product;
	Product.GridIndex = GridIndex;
	Product.Tool = Tool;
	
	if (Tool == ECPHarvestTool::None){
		const FContainerItem* Item = ContainerItems.FindByPredicate(
			[GridIndex](const FContainerItem& Item){ return Item.GridIndex == GridIndex; });
		if (!Item || !Item->Instance.IsValid()) return false;
		
		UCPForageableItemData* Data = Item->Instance.SourceItemData.Get();
		
		Product.Icon = Data->Icon.LoadSynchronous();
		Product.BuyPrice = Data->BuyPrice;
		Product.SellPrice = Data->GetSellPrice();
		Product.Stock = Item->Stacked;
		Product.Instance = Item->Instance;
	}
	else{
		UCPToolHarvestComponent* Tools = Buyer ? Buyer->FindComponentByClass<UCPToolHarvestComponent>() : nullptr;
		if (!Tools) return false;
		
		const FCPToolHarvestEquipment* Equipment = Tools->Tools.FindByPredicate(
			[Tool](const FCPToolHarvestEquipment& Entry){return Entry.Tool == Tool;});
		
		UGameInstance* GI = GetWorld()->GetGameInstance();
		UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr;
		if (!Equipment || !Equipment->Definition || !Progress) return false;
		
		const UCPToolDefinition* Definition = Equipment->Definition.Get();
		const int32 CurrentLevel = Progress->GetToolLevel(Tool);
		
		if (CurrentLevel <= 0 || !Definition->Levels.IsValidIndex(CurrentLevel)) return false;
		
		const FCPToolHarvestLevel& Current = Definition->Levels[CurrentLevel - 1];
		const FCPToolHarvestLevel& Next = Definition->Levels[CurrentLevel];
		
		Product.Icon = Definition->Levels[CurrentLevel].Icon.Get();
		Product.BuyPrice = Current.UpgradeGold;
		Product.RequiredItem = Current.UpgradeItemCost.Get();
		Product.RequiredItemCount = Current.UpgradeItemCount;
		
		Product.Stock = 1;
	}
	
	OutProduct = Product;
	return true;
}

void UCPShopContainerComponent::BeginPlay()
{
	Super::BeginPlay();

	// GridIndex를 배열 순서 그대로 자동 배정
	for (int32 i = 0; i < ContainerItems.Num(); ++i){
		ContainerItems[i].GridIndex = i;
	}
	
	UGameInstance* GI = GetWorld()->GetGameInstance();
	UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr;
	if (Progress){
		ToolLevelChangedHandle = Progress->OnToolLevelChanged.AddUObject(this, &UCPShopContainerComponent::HandleToolLevelChanged);
	}
}

void UCPShopContainerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameInstance* GI = GetWorld()->GetGameInstance();
	UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr;
	
	if (Progress){
		Progress->OnToolLevelChanged.Remove(ToolLevelChangedHandle);
	}
	ToolLevelChangedHandle.Reset();
	
	Super::EndPlay(EndPlayReason);
}

void UCPShopContainerComponent::HandleToolLevelChanged(ECPHarvestTool Tool, int32 NewLevel)
{
	OnContainerUpdated.Broadcast();
}
