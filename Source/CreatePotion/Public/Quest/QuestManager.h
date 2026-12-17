#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "QuestTypes.h"
#include "QuestManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnQuestUpdated, FName, QuestID, EQuestState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRewardGranted, int32, GoldAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDiscoveryRegistered, FName, DiscoveryId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnQuestUnlocked, FName, QuestID, FName, OwningNPCId);
// 재생 중이던 퀘스트 완료 연출이 모두 끝났을 때
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCompletionCinematicsFinished);

USTRUCT()
struct FCPQuestSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, EQuestState> QuestStates;

	UPROPERTY()
	TArray<FName> QuestResults;

	UPROPERTY()
	TMap<FName, int32> NPCStoryStages;

	UPROPERTY()
	FName PinnedQuestID = NAME_None;

	UPROPERTY()
	TSet<FName> DiscoveredIds;

	// NPC에게 잠금 힌트를 들은 발견 ID
	UPROPERTY()
	TSet<FName> HintHeardDiscoveryIds;

	// 힌트를 듣기 전에 미리 조사해 둔 발견 ID
	UPROPERTY()
	TSet<FName> PreSeenDiscoveryIds;
};

UCLASS()
class CREATEPOTION_API UQuestManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	FCPQuestSaveData GetSaveData();
	void LoadSaveData(const FCPQuestSaveData& SaveData);
	void ResetData();

	UPROPERTY()
	TObjectPtr<UDataTable> QuestScriptTable;

	UPROPERTY()
	TObjectPtr<UDataTable> QuestAnswerTable;

	UPROPERTY()
	TObjectPtr<UDataTable> RandomQuestAnswerTable;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnQuestUpdated OnQuestUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnRewardGranted OnRewardGranted;

	// 새 발견 대상이 기록됐을 때
	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnDiscoveryRegistered OnDiscoveryRegistered;

	// 발견으로 인해 퀘스트가 새로 해제됐을 때 (알림 UI 등에 사용)
	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnQuestUnlocked OnQuestUnlocked;

	// 퀘스트 완료 연출(시네마틱) 재생 시작을 알린다. 끝나면 반드시 EndCompletionCinematic과 짝을 맞춘다
	void BeginCompletionCinematic();

	// 퀘스트 완료 연출 하나가 끝났음을 알린다. 모두 끝나면 OnCompletionCinematicsFinished를 방송한다
	void EndCompletionCinematic();

	// 퀘스트 완료 연출이 하나라도 재생 중인지
	UFUNCTION(BlueprintPure, Category = "Quest|Presentation")
	bool IsCompletionCinematicPlaying() const;

	// 재생 중이던 퀘스트 완료 연출이 모두 끝났을 때 (뒤로 미룬 UI 연출을 이어 재생)
	UPROPERTY(BlueprintAssignable, Category = "Quest|Events")
	FOnCompletionCinematicsFinished OnCompletionCinematicsFinished;

	// 발견 기록. 처음 발견이면 true
	UFUNCTION(BlueprintCallable, Category = "Quest|Discovery")
	bool RegisterDiscovery(FName DiscoveryId);

	UFUNCTION(BlueprintCallable, Category = "Quest|Discovery")
	bool IsDiscovered(FName DiscoveryId) const;

	// 스토리 단계는 충족했지만 발견만 남은 퀘스트인지
	UFUNCTION(BlueprintCallable, Category = "Quest|Discovery")
	bool IsWaitingForDiscovery(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Discovery")
	TArray<FCPDialogueLine> GetLockedHintLines(FName QuestID) const;

	// 퀘스트의 잠금 힌트를 들었다고 기록 (그 퀘스트의 RequiredDiscoveryId 기준)
	// 대상을 미리 조사해 뒀다면 이때 바로 발견 처리
	void MarkHintHeard(FName QuestID);

	// 힌트를 듣기 전에 대상을 조사했다고 기록
	void MarkPreSeen(FName DiscoveryId);

	// 이 발견 ID의 힌트를 NPC에게 들었는지
	UFUNCTION(BlueprintCallable, Category = "Quest|Discovery")
	bool IsHintHeard(FName DiscoveryId) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|State")
	void AcceptQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|State")
	void CompleteQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|State")
	EQuestState GetQuestState(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool IsRandomQuest(FName QuestID) const;

	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Quest|State")
	TArray<FName> GetRandomQuestIDs(int32 MaxCount = 6) const;

	// 랜덤 퀘스트가 요구하는 효과 태그(RequestedEffects)가 전부 도감에 기록됐는지.
	// 요구 태그가 없는 퀘스트는 항상 해금 (입문용)
	UFUNCTION(BlueprintCallable, Category = "Quest|Random")
	bool IsRandomQuestUnlocked(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Journal")
	TArray<FName> GetAllTrackedQuestIDs() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Journal")
	TArray<FName> GetTrackedTownQuestIDs() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Journal")
	TArray<FName> GetTrackedRandomQuestIDs() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Goal")
	FName GetActiveGoalQuestID() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Goal")
	void SetPinnedQuest(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Goal")
	FName GetPinnedQuest() const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Goal")
	EQuestMarkerState GetMarkerStateForQuests(const TArray<FName>& QuestIDs, const TMap<FName, int32>& HeldItemCounts) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Text")
	FText GetQuestTitle(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Text")
	TArray<FCPDialogueLine> GetQuestScriptLines(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Text")
	FText GetQuestScriptTextJoined(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Text")
	FText GetQuestSummaryText(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Text")
	FText GetCodexSummaryText(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Text")
	FText GetSessionHintText(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Story")
	int32 GetNPCStoryStage(FName NPCId) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Story")
	bool IsQuestStoryUnlocked(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Story")
	TArray<FCPDialogueLine> GetNPCStoryLines(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Story")
	int32 GetQuestHintLevel(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Story")
	void SetQuestHintLevel(FName QuestID, int32 NewLevel);

	UFUNCTION(BlueprintCallable, Category = "Quest|Delivery")
	EDeliveryGrade TryDeliver(FName QuestID, const TArray<FGameplayTag>& PotionResult);

	UFUNCTION(BlueprintCallable, Category = "Quest|Delivery")
	TArray<FConditionEvaluation> EvaluateConditions(FName QuestID, const TArray<FGameplayTag>& PotionResult) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Delivery")
	FText GetReactionText(FName QuestID, const FConditionEvaluation& Evaluation) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Delivery")
	TArray<FQuestEffectRequirement> GetQuestEffectRequirements(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Delivery")
	int32 GetRewardGold(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	bool ShouldConsumeRequiredItems(FName QuestID) const;

	FCPQuestResult CreateResult(FName QuestID, const TArray<FGameplayTag>& PotionResult = TArray<FGameplayTag>());

	UFUNCTION(BlueprintCallable, Category = "Quest|Result")
	FCPQuestResult GetResult(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Result")
	bool ClearResult();

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	EQuestCompletionType GetQuestCompletionType(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	bool CompleteQuestByDialogue(FName QuestID);

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	bool TryCompleteQuestByFindTarget(FName QuestID, FName FoundTargetId);

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	FName GetTargetIdentifier(FName QuestID) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	bool TryCompleteQuestByItem(FName QuestID, const TMap<FName, int32>& HeldItemCounts);

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	bool IsItemQuestCompletable(FName QuestID, const TMap<FName, int32>& HeldItemCounts) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	void GetRequiredItemInfo(FName QuestID, TArray<FName>& OutItemIDs, int32& OutRequiredCount) const;

	UFUNCTION(BlueprintCallable, Category = "Quest|Completion")
	FText GetItemProgressText(FName QuestID, const TMap<FName, int32>& HeldItemCounts) const;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	UPROPERTY()
	TMap<FName, EQuestState> QuestStates;

	UPROPERTY()
	TArray<FName> QuestOrder;

	UPROPERTY()
	TMap<FName, int32> QuestHintLevels;

	UPROPERTY()
	TMap<FName, int32> NPCStoryStages;

	UPROPERTY()
	FName PinnedQuestID;

	UPROPERTY()
	bool bHasEverPinned = false;

	UPROPERTY()
	FCPQuestResult QuestResult;

	UPROPERTY()
	TSet<FName> DiscoveredIds;

	UPROPERTY()
	TSet<FName> HintHeardDiscoveryIds;

	UPROPERTY()
	TSet<FName> PreSeenDiscoveryIds;

	// 지금 재생 중인 퀘스트 완료 연출 수 (저장하지 않음)
	int32 ActiveCompletionCinematics = 0;

	bool IsStoryStageMet(const FQuestData& Quest) const;
	bool IsDiscoveryMet(const FQuestData& Quest) const;

	FQuestData* FindScriptData(FName QuestID) const;
	FQuestAnswerData* FindAnswerData(FName QuestID, bool* bOutIsRandom = nullptr) const;
	FText PickRandomReaction(const TArray<FText>& Reactions) const;
};