#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Quest/QuestTypes.h"
#include "CPQuestPresenceComponent.generated.h"

class UQuestManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestPresenceChanged, bool, bPresent);

/**
 * 퀘스트 상태에 따라 액터를 보이거나 숨김 (레벨이 달라도 동작)
 * - 예: 필드 보리스는 '수락 중'에만 등장, 마을 보리스는 '수락 중'에 숨김, 바위는 '완료' 후 숨김
 * - 숨길 때는 충돌·틱도 꺼서 상호작용이 되지 않음
 * - 레벨에 들어올 때(BeginPlay)와 퀘스트 상태가 바뀔 때 다시 판단
 * - 레벨 간 이동이 아니라 레벨마다 액터를 두고 '교대'시키는 용도 (OpenLevel은 맵 전체를 교체하므로)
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

	// 보이기/숨기기가 바뀔 때 (레벨 시퀀스 등 연출 연결용)
	UPROPERTY(BlueprintAssignable, Category = "Quest|Presence")
	FOnQuestPresenceChanged OnPresenceChanged;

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

private:
	UFUNCTION()
	void HandleQuestUpdated(FName InQuestID, EQuestState NewState);

	void ApplyPresence(bool bShow);
	AActor* ResolveAnchor() const;
	UQuestManager* GetQuestManager() const;

	bool bPresent = true;
	bool bInitialized = false;
};
