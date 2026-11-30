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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Quest")
		TArray<FCPDialogueLine> CompletedDialogueLines;
	};