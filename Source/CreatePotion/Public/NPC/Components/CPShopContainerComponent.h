// CPShopContainerComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/CPItemContainerComponent.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPShopContainerComponent.generated.h"

struct CREATEPOTION_API FCPShopProduct
{
	int32 GridIndex = INDEX_NONE;
	
	// None 이면 일반 상품
	ECPHarvestTool Tool = ECPHarvestTool::None;
	UTexture2D* Icon = nullptr;
	
	int32 BuyPrice = 0;
	int32 SellPrice = 0;
	int32 Stock = 0;
	
	UCPForageableItemData* RequiredItem = nullptr;
	int32 RequiredItemCount = 0;
	
	FCPItemInstance Instance;
	
	FText GetCostText(int32 Quantity) const;
};

UCLASS(ClassGroup = (CPContainer), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPShopContainerComponent : public UCPItemContainerComponent
{
	GENERATED_BODY()

public:
	UCPShopContainerComponent();
	
	TArray<FCPShopProduct> GetProducts(AActor* Buyer) const;
	bool GetProduct(int32 GridIndex, ECPHarvestTool Tool, AActor* Buyer, FCPShopProduct& OutProduct) const;
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
private:
	void HandleToolLevelChanged(ECPHarvestTool Tool, int32 NewLevel);
	
	FDelegateHandle ToolLevelChangedHandle;
};
