#pragma once

#include "CoreMinimal.h"
#include "NPC/CPBaseNPC.h"
#include "Quest/QuestTypes.h"
#include "CPQuestNPC.generated.h"

class UCPNPCComponent;
class UCPNPCDialogueWidget;
class UCPQuestNPCDataAsset;
class UWidgetComponent;
class UCPInventoryComponent;
class UQuestManager;

UCLASS()
class CREATEPOTION_API ACPQuestNPC : public ACPBaseNPC
{
	GENERATED_BODY()

public:
	ACPQuestNPC();
	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaTime) override;

	virtual void StartDialogue(AActor* Interactor);

	void SetFocused(bool bFocused);

	void HandleThrownPotionImpact(const TArray<FGameplayTag>& PotionEffectTags);

	UFUNCTION()
	virtual void ShowResultDialogue();

	virtual void UpdateOverheadWidgetsScale(float ScaleMultiplier) override;

	void SetQuestMarkerVisibility(bool bVisible);

protected:
	virtual void BeginPlay() override;

	FName FindAcceptedQuestId() const;

	virtual void OnDialogueClosed();
	void UpdateQuestMarker();

	UFUNCTION()
	void HandleQuestUpdatedForMarker(FName QuestID, EQuestState NewState);

	UFUNCTION()
	void HandleInventoryUpdatedForMarker();

	void HandleLocationFadeFinished();

	// 완료 연출이 끝나고 다시 등장했을 때 미뤄 둔 물약 결과 대사 표시
	void HandleRevealedForResult();


private:
	TArray<FCPDialogueLine> FindDialogueLines(AActor* Interactor);

	// 진행할 퀘스트가 없을 때의 대사 (발견 힌트 or 랜덤 잡담)
	TArray<FCPDialogueLine> FindChatterLines(UQuestManager* QuestManager);

	// 진행할 퀘스트가 없을 때: 인사 한 줄을 반환하고, 버튼 뒤에 이어질 대사를 PendingTalkLines에 준비
	TArray<FCPDialogueLine> BuildGreeting(UQuestManager* QuestManager);

	// 직전에 재생한 잡담 묶음 (연속 중복 방지)
	int32 LastChatterIndex = INDEX_NONE;

	// 이번 대화에서 "더 이야기하기" 버튼을 누르면 재생할 대사 (힌트 또는 잡담)
	TArray<FCPDialogueLine> PendingTalkLines;

	// PendingTalkLines가 힌트일 때 그 퀘스트 ID (버튼을 눌러 실제로 들었을 때 기록)
	FName PendingHintQuestId = NAME_None;

	// 결과 UI 표시 (대화형 퀘스트 완료 후)
	void ShowQuestResultWidget(FName QuestID);

protected:
	UPROPERTY(Transient)
	TObjectPtr<const UCPQuestNPCDataAsset> QuestData;

	UPROPERTY()
	TObjectPtr<UCPNPCDialogueWidget> ActiveDialogueWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<UCPNPCComponent> InteractableComponent;

	FName CurrentQuestId = NAME_None;

	// 대화창이 닫힐 때 결과 UI를 띄울 퀘스트
	FName PendingResultQuestId = NAME_None;

	// 이동 페이드가 끝난 뒤 결과 UI를 띄울 퀘스트
	FName ResultAfterFadeQuestId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC|Interaction")
	float StopRadius = 80.f;

	bool bIsFocused = false;

	// 지금 대화가 작별 대사인지 (닫히면 퇴장)
	bool bFarewellDialogue = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest|Marker")
	TObjectPtr<UWidgetComponent> QuestMarkerWidget;

	UPROPERTY(Transient)
	FVector InitialQuestMarkerLocation = FVector::ZeroVector;
};