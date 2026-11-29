#pragma once

#include "CoreMinimal.h"
#include "Components/CPInteractableComponent.h"
#include "Quest/QuestTypes.h"
#include "CPDiscoveryComponent.generated.h"

class UCPNPCDialogueWidget;

/**
 * 필드 발견 대상.
 * 액터에 붙이고 DiscoveryId를 지정하면, 플레이어가 상호작용(조사)했을 때
 * QuestManager에 발견이 기록되고 RequiredDiscoveryId가 같은 퀘스트가 해제된다.
 *
 * 주의: 상호작용 시스템은 액터의 첫 번째 UCPInteractableComponent만 사용하므로
 * 다른 상호작용 컴포넌트가 이미 있는 액터에는 붙이지 말 것.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CREATEPOTION_API UCPDiscoveryComponent : public UCPInteractableComponent
{
	GENERATED_BODY()

public:
	UCPDiscoveryComponent();

	virtual bool CanInteract(AActor* Interactor) const override;
	virtual bool TryInteract(AActor* Interactor) override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintPure, Category = "Discovery")
	bool IsAlreadyDiscovered() const;

	UFUNCTION(BlueprintPure, Category = "Discovery")
	FName GetDiscoveryId() const { return DiscoveryId; }

protected:
	// 퀘스트 테이블의 RequiredDiscoveryId와 매칭되는 ID
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	FName DiscoveryId = NAME_None;

	// 처음 조사했을 때 나오는 대사 (비우면 대화창 없이 기록만 함)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	TArray<FCPDialogueLine> DiscoveryLines;

	// 이미 발견한 뒤 다시 조사했을 때 나오는 대사 (비우면 DiscoveryLines 재사용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	TArray<FCPDialogueLine> RevisitLines;

	// 발견 후에는 더 이상 상호작용 불가
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	bool bDisableAfterDiscovery = false;

	// 대화창 화자 이름 (비우면 TargetName 사용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	FText SpeakerName;

	// 켜면 NPC에게 힌트를 들은 뒤에만 발견으로 기록됨
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	bool bRequireHintHeard = true;

	// 힌트를 듣기 전에 조사했을 때 대사 (발견 기록 안 함). 비우면 아무 반응 없음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	TArray<FCPDialogueLine> PreHintLines;

	// 발견 후 액터를 숨기고 충돌을 끔 (주워 간 느낌)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Discovery")
	bool bHideAfterDiscovery = false;

private:
	void ShowLines(const TArray<FCPDialogueLine>& Lines) const;
	void HideOwner() const;
};
