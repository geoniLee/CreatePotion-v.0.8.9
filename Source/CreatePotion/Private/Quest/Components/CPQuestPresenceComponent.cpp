#include "Quest/Components/CPQuestPresenceComponent.h"

#include "Kismet/GameplayStatics.h"
#include "Quest/QuestManager.h"

UCPQuestPresenceComponent::UCPQuestPresenceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCPQuestPresenceComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UQuestManager* QuestManager = GetQuestManager())
	{
		QuestManager->OnQuestUpdated.AddDynamic(this, &UCPQuestPresenceComponent::HandleQuestUpdated);
	}
	RefreshPresence();
}

void UCPQuestPresenceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UQuestManager* QuestManager = GetQuestManager())
	{
		QuestManager->OnQuestUpdated.RemoveDynamic(this, &UCPQuestPresenceComponent::HandleQuestUpdated);
	}
	Super::EndPlay(EndPlayReason);
}

void UCPQuestPresenceComponent::HandleQuestUpdated(FName InQuestID, EQuestState NewState)
{
	if (InQuestID == QuestID)
	{
		RefreshPresence();
	}
}

void UCPQuestPresenceComponent::RefreshPresence()
{
	const UQuestManager* QuestManager = GetQuestManager();
	if (!QuestManager || QuestID.IsNone()) return;   // 설정이 없으면 배치 상태 그대로

	ApplyPresence(VisibleStates.Contains(QuestManager->GetQuestState(QuestID)));
}

void UCPQuestPresenceComponent::ApplyPresence(bool bShow)
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	if (bShow)
	{
		if (const AActor* Anchor = ResolveAnchor())
		{
			Owner->SetActorLocationAndRotation(Anchor->GetActorLocation(), Anchor->GetActorRotation());
		}
	}

	Owner->SetActorHiddenInGame(!bShow);
	Owner->SetActorEnableCollision(bShow);
	Owner->SetActorTickEnabled(bShow);

	const bool bChanged = !bInitialized || bPresent != bShow;
	bPresent = bShow;
	bInitialized = true;

	if (bChanged)
	{
		OnPresenceChanged.Broadcast(bShow);
	}
}

AActor* UCPQuestPresenceComponent::ResolveAnchor() const
{
	if (AnchorPoint) return AnchorPoint;
	if (AnchorTag.IsNone()) return nullptr;

	TArray<AActor*> Tagged;
	UGameplayStatics::GetAllActorsWithTag(this, AnchorTag, Tagged);
	return Tagged.IsEmpty() ? nullptr : Tagged[0];
}

UQuestManager* UCPQuestPresenceComponent::GetQuestManager() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
}
