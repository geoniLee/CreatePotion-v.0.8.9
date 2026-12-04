// CPShopPurchasePopupWidget.cpp

#include "UI/Widgets/Common/Container/Shop/CPShopPurchasePopupWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/Slider.h"
#include "Components/Button.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Blueprint/WidgetLayoutLibrary.h"

#include "CreatePotion.h"
#include "Character/CPPlayerController.h"
#include "Components/CPHandItemContainerComponent.h"
#include "Components/CPItemContainerComponent.h"
#include "Components/CPInventoryComponent.h"
#include "Data/CPForageableItemData.h"
#include "GameInstance/Subsystem/CPToolProgressSubsystem.h"
#include "NPC/Components/CPShopContainerComponent.h"
#include "UI/Widgets/Base/CPWidgetLocationPlacer.h"
#include "UI/Widgets/Common/Container/CPItemDetailPopupWidget.h"

void UCPShopPurchasePopupWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetVisibility(ESlateVisibility::Visible);

	if (QuantitySlider) QuantitySlider->OnValueChanged.AddDynamic(this, &UCPShopPurchasePopupWidget::OnQuantityChanged);
	if (QuantityInputBox) QuantityInputBox->OnTextCommitted.AddDynamic(this, &UCPShopPurchasePopupWidget::OnQuantityTextCommitted);
	if (ConfirmButton) ConfirmButton->OnClicked.AddDynamic(this, &UCPShopPurchasePopupWidget::OnConfirmClicked);
	if (CancelButton) CancelButton->OnClicked.AddDynamic(this, &UCPShopPurchasePopupWidget::OnCancelClicked);
	if (CloseButton) CloseButton->OnClicked.AddDynamic(this, &UCPShopPurchasePopupWidget::OnCancelClicked);

	if (ConfirmButtonText)
	{
		ConfirmButtonText->SetJustification(ETextJustify::Center);

		if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(ConfirmButtonText->Slot))
		{
			ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
			ButtonSlot->SetPadding(FMargin(0.f));
		}
	}

	if (QuantitySlider)
	{
		QuantitySlider->SetStepSize(1.f);
	}
}

FReply UCPShopPurchasePopupWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (DragBorder && DragBorder->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
		{
			bIsDraggingWindow = true;
			return FReply::Handled().CaptureMouse(TakeWidget());
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UCPShopPurchasePopupWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDraggingWindow && HasMouseCapture())
	{
		float DPIScale = UWidgetLayoutLibrary::GetViewportScale(GetWorld());
		FVector2D ScaledDelta = InMouseEvent.GetCursorDelta() / DPIScale;
		FVector2D NewTranslation = GetRenderTransform().Translation + ScaledDelta;
		SetRenderTranslation(NewTranslation);
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UCPShopPurchasePopupWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDraggingWindow && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDraggingWindow = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UCPShopPurchasePopupWidget::OnPurchaseQuantityChanged(float NewValue)
{
	CurrentQuantity = FMath::RoundToInt(NewValue);
	RefreshDisplay();
}

void UCPShopPurchasePopupWidget::OnQuantityTextCommitted(const FText& NewText, ETextCommit::Type CommitType)
{
	// Enter를 누르거나 다른 곳을 클릭해 포커스를 잃었을 때만 반영
	int32 TypedValue = FCString::Atoi(*NewText.ToString());

	int32 MaxStock = QuantitySlider ? FMath::RoundToInt(QuantitySlider->GetMaxValue()) : TypedValue;
	CurrentQuantity = FMath::Clamp(TypedValue, 1, MaxStock);

	if (QuantitySlider)
	{
		QuantitySlider->SetValue(static_cast<float>(CurrentQuantity));
	}

	RefreshDisplay(); // 잘못된 값(범위 밖, 문자 등)을 입력했어도 여기서 Clamp된 값으로 다시 텍스트를 덮어씀
}

void UCPShopPurchasePopupWidget::OpenForPurchase(UCPItemContainerComponent* InShopContainer, 
	int32 InGridIndex, UCPInventoryComponent* InPlayerInventory, ECPHarvestTool InTool)
{
	UCPShopContainerComponent* Shop = Cast<UCPShopContainerComponent>(InShopContainer);
	if (!InShopContainer || !InPlayerInventory) return;

	FCPShopProduct Product;
	if (!Shop->GetProduct(InGridIndex, InTool, InPlayerInventory->GetOwner(), Product)) return;

	CurrentMode = EShopPopupMode::Buy;
	ShopContainer = Shop;
	ShopGridIndex = InGridIndex;
	PlayerInventory = InPlayerInventory;
	PlayerContainerForSale = nullptr;
	PurchaseTool = InTool;
	CurrentQuantity = 1;
	ChangeConfirmText();

	if (QuantitySlider){
		QuantitySlider->SetMinValue(1.f);
		QuantitySlider->SetMaxValue(static_cast<float>(Product.Stock));		// 현재 재고
		QuantitySlider->SetValue(1.f);
		QuantitySlider->SetStepSize(1.f);
	}

	if (ErrorMessageText){
		ErrorMessageText->SetText(FText::GetEmpty());
	}

	SetVisibility(ESlateVisibility::Visible);
	RefreshDisplay();
	PlaceNearCursor();
}

void UCPShopPurchasePopupWidget::OpenForSale(UCPItemContainerComponent* InPlayerContainer, int32 InGridIndex, UCPItemContainerComponent* InShopContainer, UCPInventoryComponent* InPlayerInventory)
{
	if (!InPlayerContainer || !InShopContainer || !InPlayerInventory) return;

	const FContainerItem* PlayerItem = InPlayerContainer->GetContainerItems().FindByPredicate(
		[InGridIndex](const FContainerItem& It) { return It.GridIndex == InGridIndex; });
	if (!PlayerItem || !PlayerItem->Instance.SourceItemData) return;

	// 한 번만 얻는 아이템은 판매 팝업을 열지 않는다.
	if (PlayerItem->Instance.SourceItemData->bOneTimeItem) return;

	CurrentMode = EShopPopupMode::Sell;
	PlayerContainerForSale = InPlayerContainer;
	ShopContainer = InShopContainer;
	ShopGridIndex = InGridIndex;              // 판매 대상 슬롯은 "플레이어 컨테이너 기준" 인덱스로 재사용
	PlayerInventory = InPlayerInventory;
	CurrentQuantity = 1;
	ChangeConfirmText();

	if (ModeTitleText){
		ModeTitleText->SetText(FText::FromString(TEXT("판매하기")));
	}

	if (QuantitySlider){
		QuantitySlider->SetMinValue(1.f);
		QuantitySlider->SetMaxValue(static_cast<float>(PlayerItem->Stacked)); // 내가 가진 수량이 최대치
		QuantitySlider->SetValue(1.f);
		QuantitySlider->SetStepSize(1.f);
	}

	if (ErrorMessageText){
		ErrorMessageText->SetText(FText::GetEmpty());
	}

	SetVisibility(ESlateVisibility::Visible);
	RefreshDisplay();
	PlaceNearCursor();
}

void UCPShopPurchasePopupWidget::OpenForSplit(UCPItemContainerComponent* InSourceContainer, int32 InGridIndex)
{
	if (!InSourceContainer) return;

	const FContainerItem* Item = InSourceContainer->GetContainerItems().FindByPredicate(
		[InGridIndex](const FContainerItem& It) { return It.GridIndex == InGridIndex; });

	// 2개 이상일때만 정상 동작하도록 개수 제한
	if (!Item || !Item->Instance.IsValid() || Item->Stacked < 2) return;

	CurrentMode = EShopPopupMode::Split;
	PlayerContainerForSale = InSourceContainer;
	ShopContainer = nullptr;
	PlayerInventory = nullptr;
	ShopGridIndex = InGridIndex;
	CurrentQuantity = 1;
	ChangeConfirmText();

	if (ModeTitleText){
		ModeTitleText->SetText(FText::FromString(TEXT("나누기")));
	}

	if (QuantitySlider){
		QuantitySlider->SetMinValue(1.f);
		QuantitySlider->SetMaxValue(static_cast<float>(Item->Stacked - 1)); // 전부 나누는 건 집기와 같으므로 제외
		QuantitySlider->SetValue(1.f);
		QuantitySlider->SetStepSize(1.f);
	}

	if (ErrorMessageText){
		ErrorMessageText->SetText(FText::GetEmpty());
	}

	SetVisibility(ESlateVisibility::Visible);
	RefreshDisplay();
	PlaceNearCursor();
}

void UCPShopPurchasePopupWidget::PlaceNearCursor()
{
	// 이전에 드래그로 옮겨둔 이동량이 남아 있으면 커서와 어긋나므로 초기화
	SetRenderTranslation(FVector2D::ZeroVector);

	SetAlignmentInViewport(FVector2D(0.f, 0.f));
	const FVector2D MousePos = UWidgetLayoutLibrary::GetMousePositionOnViewport(this);
	SetPositionInViewport(CPWidgetLocationPlacer::CalcPositionNearCursor(this, MousePos, FVector2D::ZeroVector), false);
}

void UCPShopPurchasePopupWidget::OnQuantityChanged(float NewValue)
{
	CurrentQuantity = FMath::RoundToInt(NewValue);

	if (QuantitySlider && !FMath::IsNearlyEqual(NewValue, static_cast<float>(CurrentQuantity)))
	{
		QuantitySlider->SetValue(static_cast<float>(CurrentQuantity));
	}

	RefreshDisplay();
}

void UCPShopPurchasePopupWidget::RefreshDisplay()
{
	FCPShopProduct Product;
	if (CurrentMode ==EShopPopupMode::Buy){
		UCPShopContainerComponent* Shop = Cast<UCPShopContainerComponent>(ShopContainer);
		if (!Shop || !PlayerInventory) return;
		if (!Shop->GetProduct(ShopGridIndex, PurchaseTool, PlayerInventory->GetOwner(), Product)) return;
	}
	else{
		if (!PlayerContainerForSale) return;
		const FContainerItem* Item = PlayerContainerForSale->GetContainerItems().FindByPredicate(
			[this](const FContainerItem& Entry){ return Entry.GridIndex == ShopGridIndex;});
		if (!Item || !Item->Instance.SourceItemData) return;

		UCPForageableItemData* Data = Item->Instance.SourceItemData.Get();

		Product.Icon = Data->Icon.LoadSynchronous();
		Product.BuyPrice = Data->GetSellPrice();
	}
	
	if (ItemIcon){
		ItemIcon->SetBrushFromTexture(Product.Icon, true);
	}

	const bool bShowQuantity = CurrentMode != EShopPopupMode::Buy || PurchaseTool == ECPHarvestTool::None;
	
	if (QuantityInputBox){
		QuantityInputBox->SetText(FText::AsNumber(CurrentQuantity));
		QuantityInputBox->SetVisibility(bShowQuantity ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (QuantitySlider){
		QuantitySlider->SetVisibility(bShowQuantity ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	
	if (TotalPriceText){
		if (CurrentMode == EShopPopupMode::Split){
			TotalPriceText->SetVisibility(ESlateVisibility::Collapsed); // Split엔 가격 적용 X
		}
		else{
			TotalPriceText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			TotalPriceText->SetText(Product.GetCostText(CurrentQuantity));
		}
	}
}

void UCPShopPurchasePopupWidget::OnConfirmClicked()
{
	if (CurrentMode == EShopPopupMode::Split){
		ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
		if (!PC || !PlayerContainerForSale) return;

		if (PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->IsHoldingItem()){
			if (ErrorMessageText) ErrorMessageText->SetText(FText::FromString(TEXT("이미 아이템을 들고 있습니다.")));
			return;
		}

		const FContainerItem* Item = PlayerContainerForSale->GetContainerItems().FindByPredicate(
			[this](const FContainerItem& It) { return It.GridIndex == ShopGridIndex; });

		// 팝업이 떠 있는 동안 수량이 바뀐 경우 대비
		if (!Item || !Item->Instance.IsValid() || CurrentQuantity < 1 || CurrentQuantity >= Item->Stacked){
			if (ErrorMessageText){
				ErrorMessageText->SetText(FText::FromString(TEXT("나눌 수 없는 수량입니다.")));
			}
			return;
		}

		// 차감 전에 값 복사 (RemoveItemFromContainer가 배열을 바꿀 수 있으므로)
		FContainerItem SplitItem = *Item;
		SplitItem.Stacked = CurrentQuantity;

		PlayerContainerForSale->RemoveItemFromContainer(ShopGridIndex, CurrentQuantity);
		if (PC->LeftClickPickedContainer && PC->LeftClickPickedContainer->BeginHoldingItem(SplitItem, PlayerContainerForSale, ShopGridIndex)){
			if (UCPItemDetailPopupWidget* Popup = PC->JustGetItemDetailPopup()){
				Popup->HideDetail();
			}
		}

		RequestClose();
		return;
	}

	if (CurrentMode == EShopPopupMode::Buy){
		UCPShopContainerComponent* Shop = Cast<UCPShopContainerComponent>(ShopContainer);
		if (!Shop || !PlayerInventory) return;

		FCPShopProduct Product;
		if (!Shop->GetProduct(ShopGridIndex, PurchaseTool, PlayerInventory->GetOwner(), Product)){
			if (ErrorMessageText){
				ErrorMessageText->SetText(FText::FromString(TEXT("구매할 수 없는 상품입니다.")));
			}
			return;
		}
		
		const int32 PurchaseCount = CurrentQuantity;
		
		// 팝업을 연 뒤 재고가 달라진 경우(상점 초기화 등)
        if (PurchaseCount <= 0 || PurchaseCount > Product.Stock){
        	if (ErrorMessageText){
        		ErrorMessageText->SetText(FText::FromString(TEXT("구매 가능한 수량이 아닙니다.")));
        	}
        	return;
        }
		
		UGameInstance* GI = GetGameInstance();
		UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr;
		
		int CurrentLevel = 0;
		const bool bToolUpgrade = PurchaseTool != ECPHarvestTool::None;
		
		if (bToolUpgrade){
			if (!Progress) return;
			CurrentLevel = Progress->GetToolLevel(PurchaseTool);
		}
		
		// 구매 후 가방에 배치 가능한지 확인한다.
		UCPItemContainerComponent* PurchasePreview = NewObject<UCPItemContainerComponent>(this);
		PurchasePreview->InitializeContainer(*PlayerInventory);
		
		if (Product.RequiredItemCount > 0){
			if (!Product.RequiredItem) return;
			if (!PurchasePreview->RemoveItemByID( Product.RequiredItem->GetFName(), Product.RequiredItemCount * PurchaseCount)){
				if (ErrorMessageText){
					ErrorMessageText->SetText(FText::FromString(TEXT("구매 재료가 부족합니다.")));
				}
				return;
			}
		}

		if (!bToolUpgrade){
			const int32 Leftover = PurchasePreview->TryGetItemFromInstance(Product.Instance, PurchaseCount);
			if (Leftover > 0){
				if (ErrorMessageText){
					ErrorMessageText->SetText(FText::FromString(TEXT("가방 공간이 부족합니다.")));
				}
				return;
			}
		}

		const int32 TotalPrice = Product.BuyPrice * PurchaseCount;

		// 일반 상품의 기존 지출 호출 정책 유지
		// 업그레이드는 Gold 비용이 있을 때 지출
		if ((TotalPrice > 0 || !bToolUpgrade) && !PlayerInventory->TrySpendMoney(TotalPrice)){
			if (ErrorMessageText){
				ErrorMessageText->SetText(FText::FromString(TEXT("소지 금액이 부족합니다.")));
			}
			return;
		}

		if (!bToolUpgrade){
			Shop->RemoveItemFromContainer(ShopGridIndex, PurchaseCount);
		}

		if (!bToolUpgrade || Product.RequiredItemCount > 0){
			PlayerInventory->MoveContainerItemsFrom(*PurchasePreview);
		}

		if (bToolUpgrade){
			Progress->SetToolLevel(PurchaseTool, CurrentLevel + 1);
		}
	}
	else // Sell
	{
		if (!PlayerContainerForSale || !ShopContainer || !PlayerInventory) return;

		const FContainerItem* PlayerItem = PlayerContainerForSale->GetContainerItems().FindByPredicate(
			[this](const FContainerItem& It) { return It.GridIndex == ShopGridIndex; });
		if (!PlayerItem || !PlayerItem->Instance.SourceItemData) return;

		int32 SellPricePerUnit = PlayerItem->Instance.SourceItemData->GetSellPrice();
		FCPItemInstance InstanceCopy = PlayerItem->Instance;

		int32 Leftover = ShopContainer->TryGetItemFromInstance(InstanceCopy, CurrentQuantity);
		int32 ActuallySold = CurrentQuantity - Leftover;

		if (ActuallySold <= 0){
			if (ErrorMessageText){
				ErrorMessageText->SetText(FText::FromString(TEXT("상점 재고 공간이 부족합니다.")));
			}
			return;
		}

		PlayerContainerForSale->RemoveItemFromContainer(ShopGridIndex, ActuallySold);
		PlayerInventory->TryGetMoney(SellPricePerUnit * ActuallySold);
	}

	RequestClose();
}

void UCPShopPurchasePopupWidget::ChangeConfirmText()
{
	FText Title;
	FText ConfirmLabel;

	switch (CurrentMode){
	case EShopPopupMode::Buy:
		Title = FText::FromString(PurchaseTool == ECPHarvestTool::None ? TEXT("구매하기") : TEXT("강화하기"));
		ConfirmLabel = FText::FromString(PurchaseTool == ECPHarvestTool::None ? TEXT("구매") : TEXT("강화"));
		break;
	case EShopPopupMode::Sell:
		Title = FText::FromString(TEXT("판매하기"));
		ConfirmLabel = FText::FromString(TEXT("판매"));
		break;
	case EShopPopupMode::Split:
		Title = FText::FromString(TEXT("나누기"));
		ConfirmLabel = FText::FromString(TEXT("나누기"));
		break;
	}

	if (ModeTitleText)
	{
		ModeTitleText->SetText(Title);
	}

	if (ConfirmButtonText)
	{
		ConfirmButtonText->SetText(ConfirmLabel);
	}
}

void UCPShopPurchasePopupWidget::OnCancelClicked()
{
	RequestClose();
}