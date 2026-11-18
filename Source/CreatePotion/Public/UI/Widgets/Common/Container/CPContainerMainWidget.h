// CPContainerMainWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPContainerMainWidget.generated.h"

class UCPGridSlotWidgetBase;
class UCPInventoryComponent;
class UBorder;
class UButton;
class UCanvasPanel;
class UOverlay;
class UVerticalBox;
class UCPMoneyWidget;
class UCPContainerGridWidget;
class UCPItemContainerComponent;

UCLASS()
class CREATEPOTION_API UCPContainerMainWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

public:
	// 창이 처음 초기화될 때 컴포넌트와 연결해주는 함수
	UFUNCTION(BlueprintCallable, Category = "Container|UI")
	virtual void BindContainer(UCPItemContainerComponent* InContainer);

	// 아이템 획득/사용 시 UI를 새로고침하는 함수
	UFUNCTION(BlueprintCallable, Category = "Container|UI")
	virtual void UpdateUI();
	
	void ShowContainerUI();
	void HideContainerUI();
	
	UCPItemContainerComponent* GetTargetContainer() const { return TargetContainer; }
	UCPContainerMainWidget* GetExternalContainerUI() const { return ExternalContainerUI.Get(); }
	
	void SetHighlightedGridIndex(int32 InGridIndex);
	
	virtual bool HandleEscape() override;
	
	virtual bool HandleLeftClickOnly(UCPGridSlotWidgetBase* ClickedSlot) { return false; }
	virtual bool HandleCtrlLeftClick(UCPGridSlotWidgetBase* ClickedSlot) { return false; }
	virtual bool HandleShiftLeftClick(UCPGridSlotWidgetBase* ClickedSlot) { return false; }
	virtual bool HandleAltLeftClick(UCPGridSlotWidgetBase* ClickedSlot) { return false; }
	
	virtual bool HandleItemTransferRequest(UCPGridSlotWidgetBase* SourceSlot) { return false; }

protected:
	virtual void NativeConstruct() override;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	
	virtual void HandleCloseRequested();

	// 컨테이너 슬롯 개수가 바뀌면 그리드를 다시 만든다
	UFUNCTION()
	void HandleContainerLayoutChanged();

private:
	UFUNCTION(BlueprintCallable)
	void OnCloseButtonClicked();

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	UCanvasPanel* RootCanvas;

	UPROPERTY(meta = (BindWidgetOptional))
	UBorder* TitleBar;

	UPROPERTY(meta = (BindWidgetOptional))
	UOverlay* ContentOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	UVerticalBox* MainVerticalBox;

	// 실제 데이터를 가져올 컨테이너 컴포넌트
	UPROPERTY(BlueprintReadOnly, Category = "Container")
	UCPItemContainerComponent* TargetContainer;
	
	UPROPERTY()
	TWeakObjectPtr<UCPInventoryComponent> PlayerInventory;

	// 실제 아이템을 가지고 있을 Grid
	UPROPERTY(meta = (BindWidgetOptional))
	UCPContainerGridWidget* ContainerGrid;

	// 컨테이너를 드래그 할 수 있는 Bar
	UPROPERTY(meta = (BindWidget))
	UBorder* DragBorder;

	bool bIsDraggingWindow = false;

	// Widget이 존재하면 바인딩, 없으면 nullptr
	UPROPERTY(meta = (BindWidgetOptional))
	UCPMoneyWidget* MoneyWidget;

	UPROPERTY(meta = (BindWidgetOptional))
	UButton* CloseButton;
	
private:
	UPROPERTY()
	TWeakObjectPtr<UCPContainerMainWidget> ExternalContainerUI;
};
