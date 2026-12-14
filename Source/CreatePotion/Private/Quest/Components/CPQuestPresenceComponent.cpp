#include "Quest/Components/CPQuestPresenceComponent.h"

#include "Kismet/GameplayStatics.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"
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
	UQuestManager* QuestManager = GetQuestManager();

	// 작별 전에 레벨을 떠나면 작별한 것으로 처리 (다른 레벨의 같은 NPC와 겹치지 않게)
	if (QuestManager && UsesFarewell() && !IsFarewellDone()
		&& (bPresent || bWaitingForReveal)
		&& QuestManager->GetQuestState(QuestID) == EQuestState::Completed)
	{
		QuestManager->RegisterDiscovery(FarewellDoneId);
	}

	if (QuestManager)
	{
		QuestManager->OnQuestUpdated.RemoveDynamic(this, &UCPQuestPresenceComponent::HandleQuestUpdated);
	}

	if (RevealAfterSequence)
	{
		if (ULevelSequencePlayer* Player = RevealAfterSequence->GetSequencePlayer())
		{
			Player->OnFinished.RemoveDynamic(this, &UCPQuestPresenceComponent::HandleRevealSequenceFinished);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RevealTimerHandle);
		World->GetTimerManager().ClearTimer(FarewellTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UCPQuestPresenceComponent::HandleQuestUpdated(FName InQuestID, EQuestState NewState)
{
	if (InQuestID != QuestID) return;

	// 플레이 중 완료 + 완료 후에도 보여야 함 + 연출 지정 → 연출이 끝날 때까지 숨겨 둠
	if (NewState == EQuestState::Completed && RevealAfterSequence
		&& VisibleStates.Contains(EQuestState::Completed) && !IsFarewellDone())
	{
		bWaitingForReveal = true;
		ApplyPresence(false, NewState);

		if (ULevelSequencePlayer* Player = RevealAfterSequence->GetSequencePlayer())
		{
			Player->OnFinished.AddUniqueDynamic(this, &UCPQuestPresenceComponent::HandleRevealSequenceFinished);
		}

		// 연출이 재생되지 않는 경우(필드 밖에서 완료 등) 대비
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				RevealTimerHandle, this, &UCPQuestPresenceComponent::CheckRevealSequenceStarted, 0.5f, false);
		}
		return;
	}

	RefreshPresence();
}

void UCPQuestPresenceComponent::CheckRevealSequenceStarted()
{
	if (!bWaitingForReveal) return;

	const ULevelSequencePlayer* Player = RevealAfterSequence ? RevealAfterSequence->GetSequencePlayer() : nullptr;
	if (!Player || !Player->IsPlaying())
	{
		FinishReveal();
	}
}

void UCPQuestPresenceComponent::HandleRevealSequenceFinished()
{
	FinishReveal();
}

void UCPQuestPresenceComponent::FinishReveal()
{
	if (!bWaitingForReveal) return;

	bWaitingForReveal = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RevealTimerHandle);
	}
	if (RevealAfterSequence)
	{
		if (ULevelSequencePlayer* Player = RevealAfterSequence->GetSequencePlayer())
		{
			Player->OnFinished.RemoveDynamic(this, &UCPQuestPresenceComponent::HandleRevealSequenceFinished);
		}
	}

	RefreshPresence();
	OnRevealed.Broadcast();
}

void UCPQuestPresenceComponent::RefreshPresence()
{
	if (bWaitingForReveal || bFarewellExiting) return;   // 연출·퇴장 중에는 상태를 건드리지 않음

	const UQuestManager* QuestManager = GetQuestManager();
	if (!QuestManager || QuestID.IsNone()) return;   // 설정이 없으면 배치 상태 그대로

	const EQuestState State = QuestManager->GetQuestState(QuestID);
	bool bShow = VisibleStates.Contains(State);

	// 작별을 마쳤으면 완료 상태여도 숨김
	if (State == EQuestState::Completed && IsFarewellDone())
	{
		bShow = false;
	}

	ApplyPresence(bShow, State);
}

bool UCPQuestPresenceComponent::UsesFarewell() const
{
	return !FarewellDoneId.IsNone();
}

bool UCPQuestPresenceComponent::IsFarewellDone() const
{
	const UQuestManager* QuestManager = GetQuestManager();
	return UsesFarewell() && QuestManager && QuestManager->IsDiscovered(FarewellDoneId);
}

bool UCPQuestPresenceComponent::HasPendingFarewell() const
{
	if (!UsesFarewell() || FarewellLines.IsEmpty() || !bPresent || bWaitingForReveal || bFarewellExiting) return false;

	const UQuestManager* QuestManager = GetQuestManager();
	return QuestManager
		&& QuestManager->GetQuestState(QuestID) == EQuestState::Completed
		&& !IsFarewellDone();
}

void UCPQuestPresenceComponent::PlayFarewellExit()
{
	if (bFarewellExiting || !UsesFarewell()) return;
	bFarewellExiting = true;

	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	UWorld* World = GetWorld();
	if (!CameraManager || !World)
	{
		OnFarewellFadeOutFinished();
		return;
	}

	CameraManager->StartCameraFade(0.f, 1.f, FarewellFadeDuration, FLinearColor::Black, false, true);
	World->GetTimerManager().SetTimer(
		FarewellTimerHandle, this, &UCPQuestPresenceComponent::OnFarewellFadeOutFinished, FarewellFadeDuration, false);
}

void UCPQuestPresenceComponent::OnFarewellFadeOutFinished()
{
	if (UQuestManager* QuestManager = GetQuestManager())
	{
		QuestManager->RegisterDiscovery(FarewellDoneId);
	}
	ApplyPresence(false, EQuestState::Completed);

	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	UWorld* World = GetWorld();
	if (!CameraManager || !World)
	{
		OnFarewellFadeInFinished();
		return;
	}

	CameraManager->StartCameraFade(1.f, 0.f, FarewellFadeDuration, FLinearColor::Black, false, false);
	World->GetTimerManager().SetTimer(
		FarewellTimerHandle, this, &UCPQuestPresenceComponent::OnFarewellFadeInFinished, FarewellFadeDuration, false);
}

void UCPQuestPresenceComponent::OnFarewellFadeInFinished()
{
	bFarewellExiting = false;
}

void UCPQuestPresenceComponent::ApplyPresence(bool bShow, EQuestState State)
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	if (bShow)
	{
		if (const AActor* Anchor = ResolveAnchor(State))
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

AActor* UCPQuestPresenceComponent::ResolveAnchor(EQuestState State) const
{
	FName Tag = AnchorTag;
	if (State == EQuestState::Completed && !CompletedAnchorTag.IsNone())
	{
		Tag = CompletedAnchorTag;
	}
	else if (AnchorPoint)
	{
		return AnchorPoint;
	}

	if (Tag.IsNone()) return nullptr;

	TArray<AActor*> Tagged;
	UGameplayStatics::GetAllActorsWithTag(this, Tag, Tagged);
	return Tagged.IsEmpty() ? nullptr : Tagged[0];
}

UQuestManager* UCPQuestPresenceComponent::GetQuestManager() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
}
