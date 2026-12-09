#pragma once

#include "CoreMinimal.h"
#include "Data/NPC/CPNPCDataAsset.h"
#include "Quest/QuestTypes.h"
#include "CPQuestNPCDataAsset.generated.h"

UCLASS(BlueprintType)
class CREATEPOTION_API UCPQuestNPCDataAsset : public UCPNPCDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Quest")
	TArray<FName> QuestIDs;

	// 도감 스탬프 카드 칸 수. 0이면 QuestIDs 개수를 사용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Codex", meta = (ClampMin = "0", ClampMax = "8"))
	int32 QuestStampCount = 0;

	// 스토리 단계를 기록/조회할 때 쓰는 ID (퀘스트 테이블의 OwningNPCId와 같은 값, 예: "Park")
	// 비우면 첫 퀘스트의 OwningNPCId → NPCName 순으로 자동 판단
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Quest")
	FName StoryOwnerId = NAME_None;

	// 이 NPC의 스토리 단계 ID (표시 이름 NPCName과 분리)
	UFUNCTION(BlueprintPure, Category = "NPC|Quest")
	FName GetStoryOwnerId() const;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Quest")
	TArray<FCPDialogueLine> CompletedDialogueLines;

	// 진행할 퀘스트가 없을 때 말을 걸면 나오는 인사 한 줄 (여러 개 중 랜덤 1개)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Chatter")
	TArray<FCPDialogueLine> GreetingLines;

	// 인사 뒤 "더 이야기하기" 버튼 문구. 비우면 "안녕하세요"
	// 주의: "네", "다음", "결과 보기", "안녕히 계세요"와 같은 문구는 쓰지 말 것 (버튼을 문구로 구분함)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Chatter")
	FText TalkButtonText;

	// 더 이야기하기 버튼을 눌렀을 때 재생되는 잡담 묶음 (직전과 같은 묶음은 피함)
	// 발견 대기 중인 퀘스트의 힌트(LockedHintLines)가 있으면 힌트가 우선
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Chatter")
	TArray<FCPChatterSet> IdleChatter;
};