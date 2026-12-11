#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBox.h"
#include "Quest/QuestTypes.h"
#include "CPDiscoveryTriggerVolume.generated.h"

/**
 * 플레이어가 통과하면 발견 ID를 등록하는 트리거 볼륨.
 * 예: 필드 표지판 앞에 두고 Discovery_FieldEntry를 등록 → RequiredDiscoveryId가 같은 퀘스트 해금 + 해금 알림
 * - 이미 등록된 ID면 아무 일도 일어나지 않음 (대사·알림 반복 없음, 세이브에도 유지)
 */
UCLASS()
class CREATEPOTION_API ACPDiscoveryTriggerVolume : public ATriggerBox
{
	GENERATED_BODY()

public:
	ACPDiscoveryTriggerVolume();

protected:
	virtual void BeginPlay() override;

	// 통과 시 등록할 발견 ID (여러 개 가능)
	UPROPERTY(EditInstanceOnly, Category = "Discovery")
	TArray<FName> DiscoveryIds;

	// (선택) 처음 통과할 때 보여줄 대사 (예: 표지판 문구). 비우면 해금 알림만 표시
	UPROPERTY(EditInstanceOnly, Category = "Discovery")
	TArray<FCPDialogueLine> EnterLines;

	// 대사창 화자 이름 (예: 표지판)
	UPROPERTY(EditInstanceOnly, Category = "Discovery")
	FText SpeakerName;

private:
	UFUNCTION()
	void HandleOverlap(AActor* OverlappedActor, AActor* OtherActor);

	void ShowLines(const TArray<FCPDialogueLine>& Lines) const;
};
