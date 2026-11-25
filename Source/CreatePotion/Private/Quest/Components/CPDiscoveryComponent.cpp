#include "Quest/Components/CPDiscoveryComponent.h"

#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "Quest/QuestManager.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/Dialogue/CPNPCDialogueWidget.h"

UCPDiscoveryComponent::UCPDiscoveryComponent()
{
	InteractionPrompt = FText::FromString(TEXT("조사하기"));
}

bool UCPDiscoveryComponent::IsAlreadyDiscovered() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	return QuestManager && QuestManager->IsDiscovered(DiscoveryId);
}

bool UCPDiscoveryComponent::CanInteract(AActor* Interactor) const
{
	if (!Super::CanInteract(Interactor)) return false;
	if (bDisableAfterDiscovery && IsAlreadyDiscovered()) return false;
	return true;
}

bool UCPDiscoveryComponent::TryInteract(AActor* Interactor)
{
	if (!Super::TryInteract(Interactor) || !IsValid(Interactor)) return false;

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UQuestManager* QuestManager = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return false;

	const bool bFirstTime = QuestManager->RegisterDiscovery(DiscoveryId);

	const TArray<FCPDialogueLine>& Lines = (!bFirstTime && !RevisitLines.IsEmpty()) ? RevisitLines : DiscoveryLines;
	ShowLines(Lines);

	RefreshUI();
	return true;
}

void UCPDiscoveryComponent::ShowLines(const TArray<FCPDialogueLine>& Lines) const
{
	if (Lines.IsEmpty()) return;

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UCPUIManagerSubsystem* UIManager = GI ? GI->GetSubsystem<UCPUIManagerSubsystem>() : nullptr;
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	UClass* DialogueWidgetClass = UISettings ? UISettings->NPCDialogueWidgetClass.LoadSynchronous() : nullptr;
	if (!UIManager || !DialogueWidgetClass) return;

	if (UCPNPCDialogueWidget* Widget = Cast<UCPNPCDialogueWidget>(UIManager->PushWidget(DialogueWidgetClass)))
	{
		const FText Name = SpeakerName.IsEmpty() ? FText::FromName(TargetName) : SpeakerName;
		// QuestID를 None으로 넘기면 수락/결과 버튼 없이 일반 대화로 동작
		Widget->InitDialogueLines(NAME_None, Name, Lines);
	}
}
