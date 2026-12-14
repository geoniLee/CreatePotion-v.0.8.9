#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Quest/QuestTypes.h"
#include "CPQuestPresenceComponent.generated.h"

class UQuestManager;
class ALevelSequenceActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestPresenceChanged, bool, bPresent);
DECLARE_MULTICAST_DELEGATE(FOnQuestPresenceRevealed);

/**
 * 퀘스트 상태에 따라 액터를 보이거나 숨김 (레벨이 달라도 동작)
 * - 예: 필드 보리스는 '수락 중'에만 등장, 마을 보리스는 '수락 중'에 숨김, 바위는 '완료' 후 숨김
 * - 숨길 때는 충돌·틱도 꺼서 상호작용이 되지 않음
 * - 레벨에 들어올 때(BeginPlay)와 퀘스트 상태가 바뀔 때 다시 판단
 * - 레벨 간 이동이 아니라 레벨마다 액터를 두고 '교대'시키는 용도 (OpenLevel은 맵 전체를 교체하므로)
 * - (선택) 완료 연출이 끝난 뒤 등장 → 작별 대사 → 페이드와 함께 퇴장
 */
UCLASS(ClassGroup = (Quest), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPQuestPresenceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCPQuestPresenceComponent();

	UFUNCTION(BlueprintCallable, Category = "Quest|Presence")
	void RefreshPresence();

	UFUNCTION(BlueprintPure, Category = "Quest|Presence")
	bool IsPresent() const { return bPresent; }

	// 완료 연출이 끝나기를 기다리는 중인지 (이때는 숨겨져 있음)
	bool IsWaitingForReveal() const { return bWaitingForReveal; }

	// 완료 후 아직 작별 대사를 하지 않았는지
	bool HasPendingFarewell() const;

	const TArray<FCPDialogueLine>& GetFarewellLines() const { return FarewellLines; }

	// 작별 대화가 끝난 뒤 호출: 페이드 아웃 → 작별 기록 → 숨김 → 페이드 인
	void PlayFarewellExit();

	// 보이기/숨기기가 바뀔 때 (레벨 시퀀스 등 연출 연결용)
	UPROPERTY(BlueprintAssignable, Category = "Quest|Presence")
	FOnQuestPresenceChanged OnPresenceChanged;

	// 완료 연출이 끝나고 다시 등장했을 때
	FOnQuestPresenceRevealed OnRevealed;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 기준 퀘스트
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence")
	FName QuestID = NAME_None;

	// 이 상태들일 때만 액터가 보임
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence")
	TArray<EQuestState> VisibleStates;

	// (선택) 보일 때 이 위치·회전으로 이동 (TargetPoint 등)
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence")
	TObjectPtr<AActor> AnchorPoint;

	// (선택) AnchorPoint가 비어 있으면, 같은 레벨에서 이 태그를 가진 액터 위치로 이동
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence")
	FName AnchorTag = NAME_None;

	// (선택) '완료' 상태로 보일 때 이동할 위치 태그. 비우면 AnchorPoint/AnchorTag 사용
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence|Completed")
	FName CompletedAnchorTag = NAME_None;

	// (선택) 플레이 중 완료되면 이 시퀀스가 끝날 때까지 숨겼다가 등장 (0.5초 안에 재생되지 않으면 바로 등장)
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence|Completed")
	TObjectPtr<ALevelSequenceActor> RevealAfterSequence;

	// (선택) 완료 후 말을 걸면 나오는 작별 대사. 대화가 끝나면 페이드와 함께 퇴장
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence|Completed")
	TArray<FCPDialogueLine> FarewellLines;

	// 작별 완료 기록용 ID (발견 기록에 저장되어 세이브 유지). 기록되면 완료 상태여도 숨김
	UPROPERTY(EditInstanceOnly, Category = "Quest|Presence|Completed")
	FName FarewellDoneId = NAME_None;

	// 작별 퇴장 페이드 시간 (초)
	UPROPERTY(EditAnywhere, Category = "Quest|Presence|Completed", meta = (ClampMin = "0.05", ClampMax = "2.0"))
	float FarewellFadeDuration = 0.3f;

private:
	UFUNCTION()
	void HandleQuestUpdated(FName InQuestID, EQuestState NewState);

	UFUNCTION()
	void HandleRevealSequenceFinished();

	void CheckRevealSequenceStarted();
	void FinishReveal();
	void OnFarewellFadeOutFinished();
	void OnFarewellFadeInFinished();

	bool IsFarewellDone() const;
	bool UsesFarewell() const;

	void ApplyPresence(bool bShow, EQuestState State);
	AActor* ResolveAnchor(EQuestState State) const;
	UQuestManager* GetQuestManager() const;

	bool bPresent = true;
	bool bInitialized = false;
	bool bWaitingForReveal = false;
	bool bFarewellExiting = false;

	FTimerHandle RevealTimerHandle;
	FTimerHandle FarewellTimerHandle;
};
