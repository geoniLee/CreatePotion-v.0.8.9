#include "NPC/CPQuestNPC.h" 

#include "AIController.h"
#include "Data/NPC/CPQuestNPCDataAsset.h"
#include "GameInstance/Subsystem/CPUIManagerSubsystem.h"
#include "Quest/QuestManager.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/Dialogue/CPNPCDialogueWidget.h"
#include "Components/WidgetComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CPInventoryComponent.h"
#include "NPC/Components/CPNPCComponent.h"
#include "NPC/Components/CPNPCMoveComponent.h"
#include "UI/Widgets/Common/Quest/CPQuestMarkerWidget.h"
#include "UI/Widgets/Lab/CPLabResultWidget.h"
#include "Quest/Components/CPQuestLocationComponent.h"
#include "Quest/Components/CPQuestPresenceComponent.h"


ACPQuestNPC::ACPQuestNPC() : CurrentQuestId(NAME_None)
{
	InteractableComponent = CreateDefaultSubobject<UCPNPCComponent>(TEXT("InteractableComponent"));
	InteractableComponent->SetupAttachment(RootComponent);

	QuestMarkerWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("QuestMarkerWidget"));
	QuestMarkerWidget->SetupAttachment(RootComponent);
	QuestMarkerWidget->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
	QuestMarkerWidget->SetWidgetSpace(EWidgetSpace::World);
	QuestMarkerWidget->SetTwoSided(true);
}

void ACPQuestNPC::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (QuestMarkerWidget) {
		InitialQuestMarkerLocation = QuestMarkerWidget->GetRelativeLocation();
	}
}

void ACPQuestNPC::StartDialogue(AActor* Interactor)
{
	UE_LOG(LogTemp, Log, TEXT("[%s] StartDialogue 진입"), *GetName());

	if (!IsValid(Interactor) || (ActiveDialogueWidget && ActiveDialogueWidget->IsInViewport())) return;

	UGameInstance* GameInstance = GetGameInstance();
	UCPUIManagerSubsystem* UIManager = GameInstance ? GameInstance->GetSubsystem<UCPUIManagerSubsystem>() : nullptr;
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	UClass* DialogueWidgetClass = UISettings ? UISettings->NPCDialogueWidgetClass.LoadSynchronous() : nullptr;
	if (!UIManager || !DialogueWidgetClass) return;

	// 대화 중에는 퀘스트 위치 이동 보류 (대화로 완료되는 순간 사라지는 것 방지)
	UCPQuestLocationComponent* LocationComp = FindComponentByClass<UCPQuestLocationComponent>();
	if (LocationComp)
	{
		LocationComp->SetRefreshLocked(true);
	}

	// 표시할 Text 선택 (완료 후 작별이 남아 있으면 작별 대사만)
	UCPQuestPresenceComponent* Presence = FindComponentByClass<UCPQuestPresenceComponent>();
	const bool bFarewell = Presence && Presence->HasPendingFarewell();

	TArray<FCPDialogueLine> DialogueLines = bFarewell ? Presence->GetFarewellLines() : FindDialogueLines(Interactor);
	if (DialogueLines.IsEmpty())
	{
		if (LocationComp)
		{
			LocationComp->SetRefreshLocked(false);
		}
		return;
	}

	// Widget 띄우기
	ActiveDialogueWidget = Cast<UCPNPCDialogueWidget>(UIManager->PushWidget(DialogueWidgetClass));
	if (!ActiveDialogueWidget) {
		CurrentQuestId = NAME_None;
		PendingResultQuestId = NAME_None;
		if (LocationComp)
		{
			LocationComp->SetRefreshLocked(false);
		}
		return;
	}

	// Patrol 중지
	if (MoveComponent) {
		MoveComponent->StopMoving();
	}

	FVector Direction = Interactor->GetActorLocation() - GetActorLocation();
	Direction.Z = 0.0f;
	if (!Direction.IsNearlyZero()) {
		SetActorRotation(FRotationMatrix::MakeFromX(Direction).Rotator());
	}

	// Player에게 다가감 (퀘스트 위치에 있을 때는 제자리 유지)
	const bool bAwayFromHome = LocationComp && LocationComp->IsAwayFromHome();
	if (!bAwayFromHome)
	{
		if (AAIController* AIController = Cast<AAIController>(GetController())) {
			AIController->MoveToActor(
				Interactor,
				StopRadius,
				true,
				true,
				false,
				nullptr,
				true
			);
		}
	}

	ActiveDialogueWidget->OnClosed.RemoveAll(this);
	ActiveDialogueWidget->OnClosed.AddUObject(this, &ACPQuestNPC::OnDialogueClosed);
	bFarewellDialogue = bFarewell;

	RegisterCodex();

	// 인사 뒤 "더 이야기하기" 선택지 등록 (퀘스트 대화에서는 PendingTalkLines가 비어 있어 버튼 없음)
	const FText TalkButtonText = QuestData->TalkButtonText.IsEmpty()
		? FText::FromString(TEXT("안녕하세요"))
		: QuestData->TalkButtonText;
	ActiveDialogueWidget->SetTalkChoice(TalkButtonText, PendingTalkLines);
	PendingTalkLines.Reset();

	// 버튼 뒤 대사가 힌트라면, 버튼을 눌러 실제로 들었을 때 기록
	ActiveDialogueWidget->OnTalkChoiceSelected.RemoveAll(this);
	if (!PendingHintQuestId.IsNone())
	{
		const FName HintQuestId = PendingHintQuestId;
		ActiveDialogueWidget->OnTalkChoiceSelected.AddWeakLambda(this, [this, HintQuestId]()
		{
			UGameInstance* GI = GetGameInstance();
			if (UQuestManager* QM = GI ? GI->GetSubsystem<UQuestManager>() : nullptr)
			{
				QM->MarkHintHeard(HintQuestId);
			}
		});
	}
	PendingHintQuestId = NAME_None;

	ActiveDialogueWidget->InitDialogueLines(CurrentQuestId, FText::FromName(QuestData->NPCName), DialogueLines);
}

void ACPQuestNPC::SetFocused(bool bFocused)
{
	bIsFocused = bFocused;
	if (!MoveComponent || IsValid(ActiveDialogueWidget)) return;

	if (bFocused) {
		MoveComponent->StopMoving();
		return;
	}

	// 퀘스트 위치에 있으면 순찰 재개하지 않음
	const UCPQuestLocationComponent* LocationComp = FindComponentByClass<UCPQuestLocationComponent>();
	if (LocationComp && LocationComp->IsAwayFromHome()) return;

	MoveComponent->StartMoving();
}

void ACPQuestNPC::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!QuestMarkerWidget) return;

	if (APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		FVector CameraLocation = CameraManager->GetCameraLocation();
		FVector WidgetLocation = QuestMarkerWidget->GetComponentLocation();
		FRotator LookAtRotation = (CameraLocation - WidgetLocation).Rotation();
		QuestMarkerWidget->SetWorldRotation(LookAtRotation);
	}
}

void ACPQuestNPC::HandleThrownPotionImpact(const TArray<FGameplayTag>& PotionEffectTags)
{
	if (PotionEffectTags.IsEmpty()) return;

	UGameInstance* GameInstance = GetGameInstance();
	UQuestManager* QuestManager = GameInstance ? GameInstance->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return;

	const FName QuestID = FindAcceptedQuestId();
	if (QuestID.IsNone()) return;

	const FCPQuestResult Result = QuestManager->CreateResult(QuestID, PotionEffectTags);
	CurrentQuestId = Result.QuestId;

	// 완료 연출 중이면(숨겨진 상태) 연출이 끝나고 다시 등장할 때 결과 대사 표시
	UCPQuestPresenceComponent* Presence = FindComponentByClass<UCPQuestPresenceComponent>();
	if (Presence && Presence->IsWaitingForReveal())
	{
		Presence->OnRevealed.RemoveAll(this);
		Presence->OnRevealed.AddUObject(this, &ACPQuestNPC::HandleRevealedForResult);
		return;
	}

	ShowResultDialogue();
}

void ACPQuestNPC::HandleRevealedForResult()
{
	if (UCPQuestPresenceComponent* Presence = FindComponentByClass<UCPQuestPresenceComponent>())
	{
		Presence->OnRevealed.RemoveAll(this);
	}
	ShowResultDialogue();
}

void ACPQuestNPC::ShowResultDialogue()
{
	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance) return;

	UQuestManager* QuestManager = GameInstance->GetSubsystem<UQuestManager>();
	if (!QuestManager) return;

	if (CurrentQuestId.IsNone()) return;

	FCPQuestResult DeliveryResult = QuestManager->GetResult(CurrentQuestId);
	if (DeliveryResult.QuestId.IsNone()) return;

	const FName QuestID = DeliveryResult.QuestId;

	UCPUIManagerSubsystem* UIManager = GameInstance->GetSubsystem<UCPUIManagerSubsystem>();
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	UClass* DialogueWidgetClass = UISettings ? UISettings->NPCDialogueWidgetClass.LoadSynchronous() : nullptr;
	if (!UIManager || !DialogueWidgetClass) return;

	ActiveDialogueWidget = Cast<UCPNPCDialogueWidget>(UIManager->PushWidget(DialogueWidgetClass));
	if (!ActiveDialogueWidget) return;

	if (MoveComponent) {
		MoveComponent->StopMoving();
	}

	ActiveDialogueWidget->OnClosed.RemoveAll(this);
	ActiveDialogueWidget->OnClosed.AddUObject(this, &ACPQuestNPC::OnDialogueClosed);

	TArray<FCPDialogueLine> ReactionTexts;
	const TArray<FConditionEvaluation> Evaluations = QuestManager->EvaluateConditions(DeliveryResult.QuestId, DeliveryResult.CurrentEffects);

	for (const FConditionEvaluation& Eval : Evaluations) {
		if (DeliveryResult.DeliveryGrade == EDeliveryGrade::Fail
			&& (!Eval.bWasRequested || Eval.Result != EConditionMatchResult::WrongTag)) continue;

		FText Reaction = QuestManager->GetReactionText(DeliveryResult.QuestId, Eval);
		if (!Reaction.IsEmpty()) {
			FCPDialogueLine Line;
			Line.Text = Reaction;
			ReactionTexts.Add(Line);
		}
	}

	ActiveDialogueWidget->InitDialogueLines(QuestID, FText::FromName(QuestData->NPCName), ReactionTexts);
}

void ACPQuestNPC::UpdateOverheadWidgetsScale(float ScaleMultiplier)
{
	Super::UpdateOverheadWidgetsScale(ScaleMultiplier);
	if (QuestMarkerWidget) {
		QuestMarkerWidget->SetRelativeLocation(InitialQuestMarkerLocation * ScaleMultiplier);
	}
}

void ACPQuestNPC::SetQuestMarkerVisibility(bool bVisible)
{
	if (QuestMarkerWidget)
	{
		QuestMarkerWidget->SetVisibility(bVisible);
	}
}

void ACPQuestNPC::BeginPlay()
{
	QuestData = Cast<UCPQuestNPCDataAsset>(NPCData);

	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UQuestManager* QuestManager = GI->GetSubsystem<UQuestManager>())
		{
			QuestManager->OnQuestUpdated.AddDynamic(this, &ACPQuestNPC::HandleQuestUpdatedForMarker);
		}
	}

	// 퀘스트 위치 변경 시 순찰 제어
	if (UCPQuestLocationComponent* LocationComp = FindComponentByClass<UCPQuestLocationComponent>())
	{
		LocationComp->OnLocationChanged.AddWeakLambda(this, [this](bool bAwayFromHome)
			{
				if (!MoveComponent) return;

				if (bAwayFromHome)
				{
					MoveComponent->StopMoving();
				}
				else if (!bIsFocused && !IsValid(ActiveDialogueWidget) && MoveComponent->IsMovePaused())
				{
					MoveComponent->StartMoving();
				}
			});

		// 이동 페이드가 끝나면 대기 중이던 결과 UI 표시
		LocationComp->OnFadeFinished.AddUObject(this, &ACPQuestNPC::HandleLocationFadeFinished);

		// 레벨 재진입으로 이미 퀘스트 위치에 있으면 순찰 중지
		if (LocationComp->IsAwayFromHome() && MoveComponent)
		{
			MoveComponent->StopMoving();
		}
	}

	UpdateQuestMarker();
}


FName ACPQuestNPC::FindAcceptedQuestId() const
{
	if (!QuestData) return NAME_None;

	UGameInstance* GameInstance = GetGameInstance();
	UQuestManager* QuestManager = GameInstance ? GameInstance->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestManager) return NAME_None;

	for (const FName& QuestID : QuestData->QuestIDs) {
		if (QuestID.IsNone()) continue;
		if (QuestManager->GetQuestState(QuestID) != EQuestState::Accepted) continue;
		if (QuestManager->GetQuestCompletionType(QuestID) != EQuestCompletionType::Potion) continue;
		return QuestID;
	}
	return NAME_None;
}

void ACPQuestNPC::OnDialogueClosed()
{
	UE_LOG(LogTemp, Log, TEXT("[%s] OnDialogueClosed 호출"), *GetName());

	ActiveDialogueWidget = nullptr;
	CurrentQuestId = NAME_None;

	// 작별 대화였으면 페이드와 함께 퇴장
	if (bFarewellDialogue)
	{
		bFarewellDialogue = false;
		if (UCPQuestPresenceComponent* Presence = FindComponentByClass<UCPQuestPresenceComponent>())
		{
			Presence->PlayFarewellExit();
		}
	}

	const FName ResultQuestId = PendingResultQuestId;
	PendingResultQuestId = NAME_None;

	// 대화 중 보류된 위치 이동 적용 (이동이 필요하면 여기서 페이드가 시작됨)
	UCPQuestLocationComponent* LocationComp = FindComponentByClass<UCPQuestLocationComponent>();
	if (LocationComp)
	{
		LocationComp->SetRefreshLocked(false);
	}

	// 퀘스트 위치에 있으면 순찰하지 않음 (복귀 시 이미 재개됐으면 중복 호출 방지)
	const bool bAwayFromHome = LocationComp && LocationComp->IsAwayFromHome();
	if (!bIsFocused && !bAwayFromHome && MoveComponent && MoveComponent->IsMovePaused()) {
		MoveComponent->StartMoving();
	}

	// 대화형 퀘스트 완료 → 결과 UI (페이드 중이면 끝난 뒤에 표시)
	if (!ResultQuestId.IsNone())
	{
		if (LocationComp && LocationComp->IsFading())
		{
			ResultAfterFadeQuestId = ResultQuestId;
		}
		else
		{
			ShowQuestResultWidget(ResultQuestId);
		}
	}
}

void ACPQuestNPC::HandleLocationFadeFinished()
{
	if (ResultAfterFadeQuestId.IsNone()) return;

	const FName QuestId = ResultAfterFadeQuestId;
	ResultAfterFadeQuestId = NAME_None;

	ShowQuestResultWidget(QuestId);
}


void ACPQuestNPC::HandleQuestUpdatedForMarker(FName QuestID, EQuestState NewState)
{
	if (!QuestData || !QuestData->QuestIDs.Contains(QuestID)) return;
	UpdateQuestMarker();
	if (InteractableComponent) {
		InteractableComponent->RefreshUI();
	}
}

void ACPQuestNPC::HandleInventoryUpdatedForMarker()
{
	UpdateQuestMarker();
}

TArray<FCPDialogueLine> ACPQuestNPC::FindDialogueLines(AActor* Interactor)
{
	CurrentQuestId = NAME_None;
	PendingResultQuestId = NAME_None;
	PendingTalkLines.Reset();
	if (!IsValid(Interactor) || !QuestData ) return {};

	UGameInstance* GameInstance = GetGameInstance();
	UQuestManager* QuestManager = GameInstance ? GameInstance->GetSubsystem<UQuestManager>() : nullptr;

	if (QuestData->QuestIDs.IsEmpty())
	{
		return QuestData->CompletedDialogueLines.IsEmpty()
			? BuildGreeting(QuestManager)
			: QuestData->CompletedDialogueLines;
	}

	if (!QuestManager) return {};

	for (const FName& QuestID : QuestData->QuestIDs) {
		if (QuestID.IsNone()) continue;

		const EQuestState State = QuestManager->GetQuestState(QuestID);
		// 추후 해당 위치에 배치할 텍스트 추가
		if (State == EQuestState::Completed) continue;
		// 퀘스트 수락
		if (State == EQuestState::NotAccepted) {
			if (!QuestManager->IsQuestStoryUnlocked(QuestID)) continue;

			CurrentQuestId = QuestID;
			return QuestManager->GetQuestScriptLines(QuestID);
		}

		const EQuestCompletionType CompletionType = QuestManager->GetQuestCompletionType(QuestID);
		// 대화형 퀘스트
		if (CompletionType == EQuestCompletionType::Dialogue) {
			TArray<FCPDialogueLine> DialogueLines = QuestManager->GetNPCStoryLines(QuestID);

			if (DialogueLines.IsEmpty() || !QuestManager->CompleteQuestByDialogue(QuestID)) return {};

			CurrentQuestId = QuestID;
			PendingResultQuestId = QuestID;
			return DialogueLines;
		}

		// 아이템 수집 퀘스트
		if (CompletionType == EQuestCompletionType::ItemCollection) {
			UCPInventoryComponent* Inventory = Interactor->FindComponentByClass<UCPInventoryComponent>();
			if (!Inventory) return {};

			const TMap<FName, int32> HeldItems = Inventory->GetItemCountsByID();
			if (QuestManager->TryCompleteQuestByItem(QuestID, HeldItems)) {
				if (QuestManager->ShouldConsumeRequiredItems(QuestID))
				{
					TArray<FName> RequiredItemIDs;
					int32 RequiredItemCount = 0;

					QuestManager->GetRequiredItemInfo(QuestID, RequiredItemIDs, RequiredItemCount);
					for (const FName& RequiredItemID : RequiredItemIDs) {
						Inventory->RemoveItemByID(RequiredItemID, RequiredItemCount);
					}
				}
				CurrentQuestId = QuestID;
				return QuestManager->GetNPCStoryLines(QuestID);
			}

			FCPDialogueLine HintLine;
			HintLine.Text = QuestManager->GetSessionHintText(QuestID);
			CurrentQuestId = QuestID;
			return { HintLine };
		}

		FCPDialogueLine HintLine;
		HintLine.Text = QuestManager->GetSessionHintText(QuestID);
		CurrentQuestId = QuestID;
		return { HintLine };
	}
	
	// 여기까지 왔다면 진행 가능한 퀘스트가 없음 (전부 완료 or 아직 잠김)
	bool bHasValidQuest = false;
	bool bAllCompleted = true;

	for (const FName& QuestID : QuestData->QuestIDs){
		if (QuestID.IsNone()) continue;

		bHasValidQuest = true;
		if (QuestManager->GetQuestState(QuestID) != EQuestState::Completed)
		{
			bAllCompleted = false;
			break;
		}
	}

	if (bHasValidQuest && bAllCompleted && !QuestData->CompletedDialogueLines.IsEmpty()){
		return QuestData->CompletedDialogueLines;
	}

	// 잠긴 퀘스트만 남았거나 완료 대사가 없으면 인사 → 더 이야기하기
	return BuildGreeting(QuestManager);
}

TArray<FCPDialogueLine> ACPQuestNPC::BuildGreeting(UQuestManager* QuestManager)
{
	if (!QuestData) return {};

	// 버튼 뒤에 이어질 대사 (힌트 우선, 없으면 잡담)
	PendingTalkLines = FindChatterLines(QuestManager);

	// 인사 한 줄 (비어 있는 줄은 후보에서 제외)
	TArray<int32> Candidates;
	for (int32 i = 0; i < QuestData->GreetingLines.Num(); ++i)
	{
		if (QuestData->GreetingLines[i].Text.IsEmpty()) continue;
		Candidates.Add(i);
	}

	// 인사가 없으면 버튼 없이 이어질 대사를 바로 보여줌
	if (Candidates.IsEmpty())
	{
		TArray<FCPDialogueLine> Lines = MoveTemp(PendingTalkLines);
		PendingTalkLines.Reset();

		// 힌트를 버튼 없이 바로 보여주는 경우 지금 들은 것으로 기록
		if (!PendingHintQuestId.IsNone() && QuestManager)
		{
			QuestManager->MarkHintHeard(PendingHintQuestId);
		}
		PendingHintQuestId = NAME_None;

		// 보여줄 대사가 하나도 없으면 기본 한 줄 (대화창이 아예 열리지 않는 것 방지)
		if (Lines.IsEmpty())
		{
			FCPDialogueLine DefaultLine;
			DefaultLine.Text = FText::FromString(TEXT("..."));
			Lines.Add(DefaultLine);
		}
		return Lines;
	}

	return { QuestData->GreetingLines[Candidates[FMath::RandRange(0, Candidates.Num() - 1)]] };
}

TArray<FCPDialogueLine> ACPQuestNPC::FindChatterLines(UQuestManager* QuestManager)
{
	PendingHintQuestId = NAME_None;
	if (!QuestData) return {};

	// 1) 발견만 남은 퀘스트가 있으면 힌트 대사 (QuestIDs 순서상 첫 번째)
	if (QuestManager)
	{
		for (const FName& QuestID : QuestData->QuestIDs)
		{
			if (QuestID.IsNone()) continue;
			if (!QuestManager->IsWaitingForDiscovery(QuestID)) continue;

			TArray<FCPDialogueLine> HintLines = QuestManager->GetLockedHintLines(QuestID);
			if (!HintLines.IsEmpty())
			{
				PendingHintQuestId = QuestID;
				return HintLines;
			}
		}
	}

	// 2) 랜덤 잡담 (직전 묶음은 피함)
	TArray<int32> Candidates;
	for (int32 i = 0; i < QuestData->IdleChatter.Num(); ++i)
	{
		if (QuestData->IdleChatter[i].Lines.IsEmpty()) continue;
		Candidates.Add(i);
	}
	if (Candidates.IsEmpty()) return {};

	if (Candidates.Num() > 1)
	{
		Candidates.Remove(LastChatterIndex);
	}

	LastChatterIndex = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	return QuestData->IdleChatter[LastChatterIndex].Lines;
}

void ACPQuestNPC::UpdateQuestMarker()
{
	UGameInstance* GameInstance = GetGameInstance();
	UQuestManager* QuestManager = GameInstance ? GameInstance->GetSubsystem<UQuestManager>() : nullptr;
	if (!QuestData || !QuestManager || !QuestMarkerWidget) return;

	TMap<FName, int32> HeldItemCounts;
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UCPInventoryComponent* Inventory = PlayerPawn->FindComponentByClass<UCPInventoryComponent>())
		{
			HeldItemCounts = Inventory->GetItemCountsByID();
			Inventory->OnContainerUpdated.AddUniqueDynamic(this, &ACPQuestNPC::HandleInventoryUpdatedForMarker);
		}
	}

	EQuestMarkerState State = QuestManager->GetMarkerStateForQuests(QuestData->QuestIDs, HeldItemCounts);

	if (UCPQuestMarkerWidget* MarkerWidget = Cast<UCPQuestMarkerWidget>(QuestMarkerWidget->GetUserWidgetObject()))
	{
		MarkerWidget->SetMarkerState(State);
	}
}

void ACPQuestNPC::ShowQuestResultWidget(FName QuestID)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;

	UCPUIManagerSubsystem* UIManager = GI->GetSubsystem<UCPUIManagerSubsystem>();
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	UClass* ResultWidgetClass = UISettings ? UISettings->ResultWidgetClass.LoadSynchronous() : nullptr;

	if (UIManager && ResultWidgetClass)
	{
		UCPLabResultWidget* ResultWidget = Cast<UCPLabResultWidget>(UIManager->PushWidget(ResultWidgetClass));
		if (ResultWidget && !ResultWidget->InitializeResult(QuestID))
		{
			ResultWidget->RequestClose();
		}
	}
}