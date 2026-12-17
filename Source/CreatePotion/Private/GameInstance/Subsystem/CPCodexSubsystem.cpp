// Fill out your copyright notice in the Description page of Project Settings.

#include "GameInstance/Subsystem/CPCodexSubsystem.h"

#include "Data/CPForageableItemData.h"
#include "Data/NPC/CPNPCDataAsset.h"
#include "Data/NPC/CPQuestNPCDataAsset.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "Settings/CPUISettings.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Quest/QuestManager.h"

namespace
{
	// 태그 순서와 무관하게 같은 조합이면 같은 키가 되도록 정렬 후 결합
	FString MakePotionKey(TArray<FGameplayTag> Tags)
	{
		Tags.Sort([](const FGameplayTag& A, const FGameplayTag& B){ return A.ToString() < B.ToString(); });
		TArray<FString> TagStrings;
		for (const FGameplayTag& Tag : Tags) TagStrings.Add(Tag.ToString());
		return FString::Join(TagStrings, TEXT("|"));
	}
}

FCPCodexSaveData UCPCodexSubsystem::GetSaveData() const
{
	FCPCodexSaveData SaveData;

	ForageableCodexEntries.GenerateValueArray(SaveData.ForageableEntries);
	SaveData.DiscoveredTags = DiscoveredTags;
	NPCCodexEntries.GenerateValueArray(SaveData.NPCEntries);
	SaveData.KnownPotionKeys = KnownPotionKeys.Array();

	return SaveData;
}

void UCPCodexSubsystem::LoadSaveData(const FCPCodexSaveData& SaveData)
{
	ForageableCodexEntries.Empty(SaveData.ForageableEntries.Num());
	// 채집물
	for (const FCPForageableCodexEntry& Entry : SaveData.ForageableEntries) {
		ForageableCodexEntries.Add(Entry.Entry, Entry);
	}
	
	// 발견한 태그
	DiscoveredTags = SaveData.DiscoveredTags;
	
	// NPC
	NPCCodexEntries.Empty(SaveData.NPCEntries.Num());
	for (const FCPNPCCodexEntry& Entry : SaveData.NPCEntries) {
		NPCCodexEntries.Add(Entry.Entry, Entry);
	}

	// 제작해 본 포션
	KnownPotionKeys.Reset();
	KnownPotionKeys.Append(SaveData.KnownPotionKeys);
}

void UCPCodexSubsystem::ResetData()
{
	ForageableCodexEntries.Reset();
	DiscoveredTags.Reset();
	NPCCodexEntries.Reset();
	KnownPotionKeys.Reset();
}

TArray<UCPForageableItemData*> UCPCodexSubsystem::GetRegisteredForageableItems() const
{
	TArray<TObjectPtr<UCPForageableItemData>> Keys;
	ForageableCodexEntries.GenerateKeyArray(Keys);
	
	TArray<UCPForageableItemData*> Items;
	Items.Reserve(Keys.Num());
	
	for (const TObjectPtr<UCPForageableItemData>& Key : Keys) {
		Items.Add(Key.Get());
	}
	
	// 사전 순 정렬
	Items.Sort([](const UCPForageableItemData& A, const UCPForageableItemData& B)
	{
		return A.DisplayName.ToString() < B.DisplayName.ToString();
	});
	
	return Items;
}

UCPForageableItemData* UCPCodexSubsystem::FindRegisteredItemByTag(const FGameplayTag& Tag) const
{
	if (!Tag.IsValid()) return nullptr;
	
	for (const TPair<TObjectPtr<UCPForageableItemData>, FCPForageableCodexEntry>& Pair : ForageableCodexEntries){
		UCPForageableItemData* ItemData = Pair.Key.Get();
		if (!ItemData || ItemData->TagAxes.IsEmpty() ||ItemData->TagAxes[0] != Tag) continue;
		return ItemData;
	}
	return nullptr;
}

bool UCPCodexSubsystem::DiscoverTag(FGameplayTag Tag)
{
	if (!MarkTagDiscovered(Tag)) return false;
	
	TArray<FGameplayTag> NewTags;
	NewTags.Add(Tag);
	
	OnForageableCodexUpdated.Broadcast();
	OnCodexTagsDiscovered.Broadcast(NewTags);
	return true;
}

bool UCPCodexSubsystem::IsTagDiscovered(FGameplayTag Tag) const
{
	const bool* TagState = DiscoveredTags.Find(Tag);
	return TagState && *TagState;
}

bool UCPCodexSubsystem::RecordPotion(const TArray<FGameplayTag>& EffectTags)
{
	const FString PotionKey = MakePotionKey(EffectTags);
	bool bAlreadyKnown = false;
	KnownPotionKeys.Add(PotionKey, &bAlreadyKnown);
	return !bAlreadyKnown;
}

bool UCPCodexSubsystem::IsPotionKnown(const TArray<FGameplayTag>& EffectTags) const
{
	return KnownPotionKeys.Contains(MakePotionKey(EffectTags));
}

TArray<FGameplayTag> UCPCodexSubsystem::DiscoverTags(const TArray<FGameplayTag>& Tags, bool bNotify)
{
	TArray<FGameplayTag> NewTags;
	for (const FGameplayTag& Tag : Tags)
	{
		if (MarkTagDiscovered(Tag))
		{
			NewTags.Add(Tag);
		}
	}
	
	if (NewTags.Num() > 0)
	{
		OnForageableCodexUpdated.Broadcast();
		// bNotify가 false면 호출자가 원하는 시점에 직접 알림
		if (bNotify)
		{
			OnCodexTagsDiscovered.Broadcast(NewTags);
		}
	}
	return NewTags;
}

bool UCPCodexSubsystem::GetForageableEntry(UCPForageableItemData* ItemData, 
                                           FCPForageableCodexEntry* OutForageableEntry) const
{
	if (!ItemData) return false;
	
	const FCPForageableCodexEntry* CodexEntry = ForageableCodexEntries.Find(ItemData);
	if (!CodexEntry) return false;
	
	// 구조체 인자가 들어왔을 경우 Subsystem의 값으로 초기화
	if (OutForageableEntry){
		*OutForageableEntry = *CodexEntry;	
	}
	return true;
}

TArray<UCPNPCDataAsset*> UCPCodexSubsystem::GetRegisteredNPCDatas() const
{
	TArray<TObjectPtr<UCPNPCDataAsset>> Keys;
	NPCCodexEntries.GenerateKeyArray(Keys);
	
	TArray<UCPNPCDataAsset*> NPCDatas;
	NPCDatas.Reserve(Keys.Num());
	
	for (const TObjectPtr<UCPNPCDataAsset>& Key : Keys) {
		NPCDatas.Add(Key.Get());
	}
	
	NPCDatas.Sort([](const UCPNPCDataAsset& A, const UCPNPCDataAsset& B)
	{
		return A.NPCName.ToString() < B.NPCName.ToString();
	});
	
	return NPCDatas;
}

bool UCPCodexSubsystem::RecordForageableEntry(UCPForageableItemData* ItemData)
{
	if (!ItemData) return false;
	
	if (!ItemData->TagAxes.IsEmpty()){
		DiscoveredTags.Add(ItemData->TagAxes[0], true);	
	}
	
	// 등록이 되어 있는 경우 채집 횟수 증가
	if (FCPForageableCodexEntry* CodexEntry = ForageableCodexEntries.Find(ItemData)){
		CodexEntry->HarvestCount++;
		
		if (CodexEntry->Level < MaxLevel && CodexEntry->HarvestCount >= RequiredCount[CodexEntry->Level]){
			CodexEntry->Level++;
		}
		
		OnForageableCodexUpdated.Broadcast();
		return true;
	}
	else
	{
		// 채집물 등록
		FCPForageableCodexEntry NewEntry;
		NewEntry.Entry = ItemData;
		ForageableCodexEntries.Add(ItemData, NewEntry);
		
		OnForageableCodexUpdated.Broadcast();
		OnForageableCodexRegistered.Broadcast(ItemData);
		return true;	
	}
	
	
}

bool UCPCodexSubsystem::RegisterNPCEntry(UCPNPCDataAsset* NPCData)
{
	if (NPCCodexEntries.Contains(NPCData)) return true;
	
	FCPNPCCodexEntry NewEntry;
	NewEntry.Entry = NPCData;
	NPCCodexEntries.Add(NPCData, NewEntry);
	
	OnNPCCodexUpdated.Broadcast();
	return true;
}

void UCPCodexSubsystem::RequestQuestStampReveal(FName QuestID)
{
	if (QuestID.IsNone()) return;

	// 퀘스트 완료 시네마틱이 재생 중이면 끝날 때까지 도감 열기를 미룬다
	UQuestManager* QuestManager = GetGameInstance()->GetSubsystem<UQuestManager>();
	if (QuestManager && QuestManager->IsCompletionCinematicPlaying())
	{
		DeferredStampQuestID = QuestID;
		QuestManager->OnCompletionCinematicsFinished.AddUniqueDynamic(this, &UCPCodexSubsystem::HandleCompletionCinematicsFinished);
		return;
	}

	// 이 퀘스트를 가진 등록된 NPC 찾기
	UCPNPCDataAsset* OwnerNPC = nullptr;
	for (const TPair<TObjectPtr<UCPNPCDataAsset>, FCPNPCCodexEntry>& Pair : NPCCodexEntries){
		const UCPQuestNPCDataAsset* QuestNPCData = Cast<UCPQuestNPCDataAsset>(Pair.Key);
		if (QuestNPCData && QuestNPCData->QuestIDs.Contains(QuestID)){
			OwnerNPC = Pair.Key;
			break;
		}
	}
	if (!OwnerNPC) return;

	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	UClass* CodexWidgetClass = UISettings ? UISettings->CodexMainWidgetClass.LoadSynchronous() : nullptr;
	UCPUIManagerSubsystem* UIManager = GetGameInstance()->GetSubsystem<UCPUIManagerSubsystem>();
	if (!UIManager || !CodexWidgetClass) return;

	PendingStampNPC = OwnerNPC;

	// 이미 열려 있으면 그대로 사용, 아니면 연다 (BindEvents 후 아래 브로드캐스트를 받는다)
	if (!UIManager->FindOpenWidget(CodexWidgetClass)){
		if (!UIManager->PushWidget(CodexWidgetClass)){
			PendingStampNPC = nullptr;
			return;
		}
	}
	OnCodexNPCSelected.Broadcast(OwnerNPC);
}

bool UCPCodexSubsystem::ConsumePendingStamp(const UCPNPCDataAsset* NPCData)
{
	if (!NPCData || PendingStampNPC != NPCData) return false;
	PendingStampNPC = nullptr;
	return true;
}

void UCPCodexSubsystem::HandleCompletionCinematicsFinished()
{
	if (UQuestManager* QuestManager = GetGameInstance()->GetSubsystem<UQuestManager>())
	{
		QuestManager->OnCompletionCinematicsFinished.RemoveDynamic(this, &UCPCodexSubsystem::HandleCompletionCinematicsFinished);
	}

	const FName QuestID = DeferredStampQuestID;
	DeferredStampQuestID = NAME_None;

	// 레벨 이동·PIE 종료로 컨트롤러 EndPlay에서 풀린 경우에는 사라질 월드에 도감을 열지 않는다
	const UWorld* World = GetGameInstance()->GetWorld();
	if (!World || World->bIsTearingDown) return;

	RequestQuestStampReveal(QuestID);
}

bool UCPCodexSubsystem::MarkTagDiscovered(const FGameplayTag& Tag)
{
	if (!Tag.IsValid() || IsTagDiscovered(Tag)) return false;
		
	DiscoveredTags.Add(Tag, true);
	return true;
}
