// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/NPC/CPQuestNPCDataAsset.h"

#include "Engine/DataTable.h"
#include "Settings/CPDTSettings.h"

FName UCPQuestNPCDataAsset::GetStoryOwnerId() const
{
	// 1) 명시적으로 지정한 ID
	if (!StoryOwnerId.IsNone()) return StoryOwnerId;

	// 2) 첫 퀘스트의 OwningNPCId (퀘스트 진행이 단계를 기록하는 ID와 같음)
	if (const UCPDTSettings* Settings = GetDefault<UCPDTSettings>())
	{
		if (const UDataTable* ScriptTable = Settings->QuestScriptTable.LoadSynchronous())
		{
			for (const FName& QuestID : QuestIDs)
			{
				if (QuestID.IsNone()) continue;

				if (const FQuestData* Quest = ScriptTable->FindRow<FQuestData>(QuestID, TEXT(""), false))
				{
					return Quest->OwningNPCId;
				}
			}
		}
	}

	// 3) 표시 이름
	return NPCName;
}
