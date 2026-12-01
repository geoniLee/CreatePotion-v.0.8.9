// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Codex/CPNPCCodexWidget.h"

#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Data/NPC/CPNPCDataAsset.h"
#include "Data/NPC/CPQuestNPCDataAsset.h"
//include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Quest/QuestManager.h"
#include "UI/Widgets/Common/Codex/CPNPCQuestButtonWidget.h"
#include "UI/Widgets/Common/Codex/CPQuestStampCardWidget.h"

void UCPNPCCodexWidget::BindEvents()
{
	Super::BindEvents();
	if (QuestStampCard){
		QuestStampCard->OnStampClicked.AddUniqueDynamic(this, &UCPNPCCodexWidget::HandleQuestButtonClicked);
	}
}

void UCPNPCCodexWidget::UnbindEvents()
{
	if (QuestStampCard){
		QuestStampCard->OnStampClicked.RemoveDynamic(this, &UCPNPCCodexWidget::HandleQuestButtonClicked);
	}
	Super::UnbindEvents();
}

void UCPNPCCodexWidget::SetNPCData(UCPNPCDataAsset* InNPCData)
{
	CurrentNPCData = InNPCData;
	RefreshCodex();
}

void UCPNPCCodexWidget::RefreshCodex()
{
	if (!CurrentNPCData) return;
	
	FocusQuestID = NAME_None;
	
	UTexture2D* ImageTexture = CurrentNPCData->CodexImage.LoadSynchronous();
	Img_NPC->SetBrushFromTexture(ImageTexture);
	Txt_Name->SetText(FText::FromName(CurrentNPCData->NPCName));
	Txt_QuestTitle->SetText(FText::GetEmpty());
	Txt_QuestTitle->SetVisibility(ESlateVisibility::Collapsed);
	RefreshNPCDescription();
	
	RefreshCompletedQuestButtons();
	RefreshQuestStampCard();
}

void UCPNPCCodexWidget::RefreshQuestStampCard()
{
	if (!QuestStampCard) return;

	const UCPQuestNPCDataAsset* QuestNPCData = Cast<UCPQuestNPCDataAsset>(CurrentNPCData);
	const int32 Total = !QuestNPCData ? 0
		: (QuestNPCData->QuestStampCount > 0 ? QuestNPCData->QuestStampCount : QuestNPCData->QuestIDs.Num());

	// 퀘스트가 없는 NPC는 카드 숨김
	if (Total <= 0){
		QuestStampCard->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const UGameInstance* GI = GetGameInstance();
	const UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;

	// 칸 i = QuestIDs[i], QuestIDs보다 칸이 많으면 남는 칸은 빈 칸
	TArray<FCPQuestStampSlot> Slots;
	Slots.SetNum(FMath::Min(Total, 8));
	for (int32 i = 0; i < Slots.Num(); ++i){
		if (!QuestNPCData->QuestIDs.IsValidIndex(i)) continue;

		FCPQuestStampSlot& SlotInfo = Slots[i];
		SlotInfo.QuestID = QuestNPCData->QuestIDs[i];
		SlotInfo.bCompleted = QuestManager && !SlotInfo.QuestID.IsNone()
			&& QuestManager->GetQuestState(SlotInfo.QuestID) == EQuestState::Completed;
		if (SlotInfo.bCompleted) SlotInfo.Title = QuestManager->GetQuestTitle(SlotInfo.QuestID);
	}

	// 방금 완료한 퀘스트가 있으면 마지막 도장을 찍는 연출
	UCPCodexSubsystem* CodexSubsystem = GI ? GI->GetSubsystem<UCPCodexSubsystem>() : nullptr;
	const bool bAnimate = CodexSubsystem && CodexSubsystem->ConsumePendingStamp(CurrentNPCData);

	QuestStampCard->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	QuestStampCard->SetQuestSlots(Slots, bAnimate);
	QuestStampCard->ApplyFocusState(FocusQuestID);
}

void UCPNPCCodexWidget::RefreshCompletedQuestButtons()
{
	if (!SB_Quest) return;
	SB_Quest->ClearChildren();
	QuestButtons.Empty();
	
	const UCPQuestNPCDataAsset* QuestNPCData = Cast<UCPQuestNPCDataAsset>(CurrentNPCData);
	if (!QuestNPCData || !QuestButtonWidgetClass) return;
	
	const UGameInstance* GI = GetGameInstance();
	UQuestManager* QuestManager =GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return;
	
	TArray<FName> QuestIDs;
	QuestIDs.Append(QuestNPCData->QuestIDs);
	
	for (const FName& QuestID : QuestIDs){
		if (QuestID.IsNone() || QuestManager->GetQuestState(QuestID) != EQuestState::Completed) continue;
		
		UCPNPCQuestButtonWidget* QuestButton = CreateWidget<UCPNPCQuestButtonWidget>(this, QuestButtonWidgetClass);
		if (!QuestButton) continue;
		
		QuestButton->SetQuest(QuestID, QuestManager->GetQuestTitle(QuestID));
		QuestButton->ApplyFocusState(FocusQuestID);
		QuestButton->OnNPCQuestButtonClicked.AddDynamic(this, &UCPNPCCodexWidget::HandleQuestButtonClicked);
		SB_Quest->AddChild(QuestButton);
		QuestButtons.Add(QuestButton);
	}
}

void UCPNPCCodexWidget::RefreshNPCDescription()
{
	Txt_Description->SetText(FText::GetEmpty());
	
	if (!CurrentNPCData || !Txt_Description || !NPCStringTable) return;
	if (CurrentNPCData->CodexTextKey.IsNone()) return;
	
	const UGameInstance* GI = GetGameInstance();
	const UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return;
	
	// 퀘스트 진행이 단계를 기록한 ID로 조회 (표시 이름 NPCName과 다를 수 있음)
	const UCPQuestNPCDataAsset* QuestNPCData = Cast<UCPQuestNPCDataAsset>(CurrentNPCData);
	const FName StoryOwnerId = QuestNPCData ? QuestNPCData->GetStoryOwnerId() : CurrentNPCData->NPCName;
	const int32 StoryStage = QuestManager->GetNPCStoryStage(StoryOwnerId);
	const FString TextKeyString = FString::Printf(
		TEXT("%s.%02d"), *CurrentNPCData->CodexTextKey.ToString(), StoryStage);
	
	// 현재 단계의 문구 하나만 표시 (키가 없으면 비워 둠)
	const FStringTableConstRef Table = NPCStringTable->GetStringTable();
	if (!Table->FindEntry(FTextKey(TextKeyString)).IsValid()) return;

	const FName TableId = NPCStringTable->GetStringTableId();
	Txt_Description->SetText(FText::FromStringTable(TableId, TextKeyString));
}

void UCPNPCCodexWidget::SetQuestDescription(FName QuestID)
{
	const UGameInstance* GI = GetGameInstance();
	UQuestManager* QuestManager =GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager || !Txt_Description) return;
	
	Txt_QuestTitle->SetText(QuestManager->GetQuestTitle(QuestID));
	Txt_QuestTitle->SetVisibility(ESlateVisibility::Visible);
	Txt_Description->SetText(QuestManager->GetCodexSummaryText(QuestID));
}

void UCPNPCCodexWidget::HandleQuestButtonClicked(FName QuestID)
{
	if (FocusQuestID == QuestID){
		FocusQuestID = NAME_None;
		
		// NPC Description으로 변경
		Txt_QuestTitle->SetText(FText::GetEmpty());
		Txt_QuestTitle->SetVisibility(ESlateVisibility::Collapsed);
		RefreshNPCDescription();
	}else{
		FocusQuestID = QuestID;
		SetQuestDescription(QuestID);	
	}
	
	for (UCPNPCQuestButtonWidget* QuestButton : QuestButtons){
		if (!QuestButton) continue;
		QuestButton->ApplyFocusState(FocusQuestID);
	}
	if (QuestStampCard) QuestStampCard->ApplyFocusState(FocusQuestID);
}
