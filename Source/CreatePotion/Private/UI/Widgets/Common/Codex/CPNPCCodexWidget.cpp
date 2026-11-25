// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Codex/CPNPCCodexWidget.h"

#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Data/NPC/CPNPCDataAsset.h"
#include "Data/NPC/CPQuestNPCDataAsset.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Quest/QuestManager.h"
#include "UI/Widgets/Common/Codex/CPNPCQuestButtonWidget.h"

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
	
	// 이 NPC에게 할당된 퀘스트 중 완료한 개수만큼 이야기를 공개
	// (0개 완료: 안내 문구 / 1개 완료: .00~.01 / 전부 완료: 전체)
	int32 CompletedCount = 0;
	if (const UCPQuestNPCDataAsset* QuestNPCData = Cast<UCPQuestNPCDataAsset>(CurrentNPCData)){
		for (const FName& QuestID : QuestNPCData->QuestIDs){
			if (QuestID.IsNone()) continue;
			if (QuestManager->GetQuestState(QuestID) == EQuestState::Completed) ++CompletedCount;
		}
	}

	// 아직 해결한 퀘스트가 없으면 이야기를 보여주지 않음
	if (CompletedCount == 0){
		Txt_Description->SetText(FText::FromString(TEXT("아직 알려진 이야기가 없습니다.")));
		return;
	}
	
	const FName TableId = NPCStringTable->GetStringTableId();
	const FStringTableConstRef Table = NPCStringTable->GetStringTable();

	// 0단계부터 완료한 퀘스트 수까지의 문구를 이어서 표시 (키가 없는 단계는 건너뜀)
	TArray<FText> Pages;
	for (int32 Stage = 0; Stage <= CompletedCount; ++Stage){
		const FString TextKeyString = FString::Printf(
			TEXT("%s.%02d"), *CurrentNPCData->CodexTextKey.ToString(), Stage);
		if (!Table->FindEntry(FTextKey(TextKeyString)).IsValid()) continue;

		Pages.Add(FText::FromStringTable(TableId, TextKeyString));
	}

	Txt_Description->SetText(FText::Join(FText::FromString(TEXT("\n\n")), Pages));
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
}
