// CPInventoryMainWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Common/Container/CPContainerMainWidget.h"
#include "CPInventoryMainWidget.generated.h"

class UCPShopPurchasePopupWidget;

UCLASS()
class CREATEPOTION_API UCPInventoryMainWidget : public UCPContainerMainWidget
{
	GENERATED_BODY()
	
public:
	UCPShopPurchasePopupWidget* GetOrCreateShopPopup();
	
protected:
	virtual void HandleCloseRequested() override;
	
	UPROPERTY(EditAnywhere, Category = "Shop|UI")
	TSubclassOf<UCPShopPurchasePopupWidget> ShopPopupWidgetClass;
};
