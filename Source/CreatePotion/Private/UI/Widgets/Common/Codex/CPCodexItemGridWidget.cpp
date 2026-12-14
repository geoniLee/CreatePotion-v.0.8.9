// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Codex/CPCodexItemGridWidget.h"
#include "UI/Widgets/Common/Codex/CPCodexItemSlotWidget.h"
#include "Components/UniformGridPanel.h"

UCPCodexItemGridWidget::UCPCodexItemGridWidget() : GridColumn(3)
{
}

void UCPCodexItemGridWidget::NativeConstruct()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	CodexSubsystem = GI->GetSubsystem<UCPCodexSubsystem>();
	if (!CodexSubsystem) return;
	
	Super::NativeConstruct();
	
	SetItemData();
}

void UCPCodexItemGridWidget::BindEvents()
{
	Super::BindEvents();
	CodexSubsystem->OnForageableCodexUpdated.AddUniqueDynamic(this, &UCPCodexItemGridWidget::SetItemData);
}

void UCPCodexItemGridWidget::UnbindEvents()
{
	Super::UnbindEvents();
	CodexSubsystem->OnForageableCodexUpdated.RemoveDynamic(this, &UCPCodexItemGridWidget::SetItemData);
}

void UCPCodexItemGridWidget::SetItemData()
{
	TArray<UCPForageableItemData*> ItemDatas = CodexSubsystem->GetRegisteredForageableItems();
	if (SlotWidgets.Num() != ItemDatas.Num()){
		GenerateSlots(ItemDatas.Num());
	}
	
	for (int32 i = 0; i < SlotWidgets.Num(); ++i){
		if (ItemDatas.IsValidIndex(i)){
			SlotWidgets[i]->SetItemData(ItemDatas[i]);
		}
		else continue;
	}
}

void UCPCodexItemGridWidget::GenerateSlots(int32 TotalSlotCount)
{
	if (!IsValid(Grid_ItemCodex) || !IsValid(CodexItemSlotWidgetClass)) return;
	
	Grid_ItemCodex->ClearChildren();
	SlotWidgets.Empty();
	
	for (int32 i = 0; i < TotalSlotCount; i++){
		UCPCodexItemSlotWidget* NewSlot = CreateWidget<UCPCodexItemSlotWidget>(this, CodexItemSlotWidgetClass);
		if (!IsValid(NewSlot)) continue;
		
		const int32 Row = i / GridColumn;
		const int32 Col = i % GridColumn;
		
		Grid_ItemCodex->AddChildToUniformGrid(NewSlot, Row, Col);
		
		SlotWidgets.Add(NewSlot);
	}
}
