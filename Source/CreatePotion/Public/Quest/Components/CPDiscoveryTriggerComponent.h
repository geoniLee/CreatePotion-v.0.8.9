#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Quest/QuestTypes.h"
#include "CPDiscoveryTriggerComponent.generated.h"

/**
 * 트리거 액터(TriggerBox 등)에 붙여서, 플레이어가 겹치면 발견 ID를 등록하는 컴포넌트.
 * 예: 협곡 입구 TriggerBox에 붙이고 Discovery_FieldEntry 등록 → 해당 퀘스트 해금 + 해금 알림
 * - 이미 등록된 ID면 아무 일도 일어나지 않음 (대사·알림 반복 없음, 세이브에도 유지)
 * - 붙은 액터의 충돌이 플레이어와 Overlap되어야 함 (TriggerBox 기본 설정이면 OK)
 */
UCLASS(ClassGroup = (Quest), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPDiscoveryTriggerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCPDiscoveryTriggerComponent();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 통과 시 등록할 발견 ID (여러 개 가능)
	UPROPERTY(EditAnywhere, Category = "Discovery")
	TArray<FName> DiscoveryIds;

	// (선택) 처음 통과할 때 보여줄 대사 (예: 표지판 문구). 비우면 해금 알림만 표시
	UPROPERTY(EditAnywhere, Category = "Discovery")
	TArray<FCPDialogueLine> EnterLines;

	// 대사창 화자 이름 (예: 표지판)
	UPROPERTY(EditAnywhere, Category = "Discovery")
	FText SpeakerName;

private:
	UFUNCTION()
	void HandleOverlap(AActor* OverlappedActor, AActor* OtherActor);

	void ShowLines(const TArray<FCPDialogueLine>& Lines) const;
};
