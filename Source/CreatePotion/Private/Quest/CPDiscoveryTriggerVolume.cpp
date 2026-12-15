#include "Quest/CPDiscoveryTriggerVolume.h"

#include "GameFramework/Pawn.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "Quest/QuestManager.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/Dialogue/CPNPCDialogueWidget.h"

ACPDiscoveryTriggerVolume::ACPDiscoveryTriggerVolume()
{
}

void ACPDiscoveryTriggerVolume::BeginPlay()
{
	Super::BeginPlay();

	OnActorBeginOverlap.AddDynamic(this, &ACPDiscoveryTriggerVolume::HandleOverlap);
}

void ACPDiscoveryTriggerVolume::HandleOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	UGameInstance* GI = GetGameInstance();
	UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return;

	// 새로 등록된 ID가 하나라도 있을 때만 대사 표시
	bool bAnyNew = false;
	for (const FName& DiscoveryId : DiscoveryIds)
	{
		if (QuestManager->RegisterDiscovery(DiscoveryId))
		{
			bAnyNew = true;
		}
	}

	if (bAnyNew)
	{
		ShowLines(EnterLines);
	}
}

void ACPDiscoveryTriggerVolume::ShowLines(const TArray<FCPDialogueLine>& Lines) const
{
	if (Lines.IsEmpty()) return;

	UGameInstance* GI = GetGameInstance();
	UCPUIManagerSubsystem* UIManager = GI ? GI->GetSubsystem<UCPUIManagerSubsystem>() : nullptr;
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	UClass* DialogueWidgetClass = UISettings ? UISettings->NPCDialogueWidgetClass.LoadSynchronous() : nullptr;
	if (!UIManager || !DialogueWidgetClass) return;

	if (UCPNPCDialogueWidget* Widget = Cast<UCPNPCDialogueWidget>(UIManager->PushWidget(DialogueWidgetClass)))
	{
		// QuestID를 None으로 넘기면 수락/결과 버튼 없이 일반 대화로 동작
		Widget->InitDialogueLines(NAME_None, SpeakerName, Lines);
	}
}
