#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Quest/QuestManager.h"

#if !UE_BUILD_SHIPPING

namespace CPQuestDebug
{
	static UQuestManager* GetQuestManager(UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		UQuestManager* QM = GI ? GI->GetSubsystem<UQuestManager>() : nullptr;
		if (!QM)
		{
			UE_LOG(LogTemp, Warning, TEXT("[QuestDebug] QuestManager 없음 (플레이 중에 실행하세요)"));
		}
		return QM;
	}

	static const TCHAR* StateToString(EQuestState State)
	{
		switch (State)
		{
		case EQuestState::Accepted:  return TEXT("Accepted");
		case EQuestState::Completed: return TEXT("Completed");
		default:                     return TEXT("NotAccepted");
		}
	}
}

// 퀘스트 완료 (여러 개 가능, 수락 안 한 퀘스트도 바로 완료) - 스토리 단계·도구 해금·NPC 교대까지 함께 반영
static FAutoConsoleCommandWithWorldAndArgs GCPQuestComplete(
	TEXT("CP.Quest.Complete"),
	TEXT("Usage: CP.Quest.Complete <QuestID> [QuestID ...]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UQuestManager* QM = CPQuestDebug::GetQuestManager(World);
		if (!QM) return;
		for (const FString& Id : Args)
		{
			QM->CompleteQuest(FName(*Id));
			UE_LOG(LogTemp, Log, TEXT("[QuestDebug] Complete %s -> %s"), *Id, CPQuestDebug::StateToString(QM->GetQuestState(FName(*Id))));
		}
	}));

// 퀘스트 수락
static FAutoConsoleCommandWithWorldAndArgs GCPQuestAccept(
	TEXT("CP.Quest.Accept"),
	TEXT("Usage: CP.Quest.Accept <QuestID>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UQuestManager* QM = CPQuestDebug::GetQuestManager(World);
		if (!QM || Args.IsEmpty()) return;
		QM->AcceptQuest(FName(*Args[0]));
		UE_LOG(LogTemp, Log, TEXT("[QuestDebug] Accept %s -> %s"), *Args[0], CPQuestDebug::StateToString(QM->GetQuestState(FName(*Args[0]))));
	}));

// 발견 등록 (해금 알림까지 동작)
static FAutoConsoleCommandWithWorldAndArgs GCPQuestDiscover(
	TEXT("CP.Quest.Discover"),
	TEXT("Usage: CP.Quest.Discover <DiscoveryId> [DiscoveryId ...]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UQuestManager* QM = CPQuestDebug::GetQuestManager(World);
		if (!QM) return;
		for (const FString& Id : Args)
		{
			const bool bNew = QM->RegisterDiscovery(FName(*Id));
			UE_LOG(LogTemp, Log, TEXT("[QuestDebug] Discover %s -> %s"), *Id, bNew ? TEXT("등록") : TEXT("이미 등록됨"));
		}
	}));

// 힌트 들음 처리 (그 퀘스트의 발견 대상을 미리 봤다면 즉시 발견까지)
static FAutoConsoleCommandWithWorldAndArgs GCPQuestHint(
	TEXT("CP.Quest.Hint"),
	TEXT("Usage: CP.Quest.Hint <QuestID>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UQuestManager* QM = CPQuestDebug::GetQuestManager(World);
		if (!QM || Args.IsEmpty()) return;
		QM->MarkHintHeard(FName(*Args[0]));
		UE_LOG(LogTemp, Log, TEXT("[QuestDebug] Hint heard: %s"), *Args[0]);
	}));

// 퀘스트 상태 확인
static FAutoConsoleCommandWithWorldAndArgs GCPQuestStatus(
	TEXT("CP.Quest.Status"),
	TEXT("Usage: CP.Quest.Status <QuestID> [QuestID ...]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UQuestManager* QM = CPQuestDebug::GetQuestManager(World);
		if (!QM) return;
		for (const FString& Id : Args)
		{
			UE_LOG(LogTemp, Log, TEXT("[QuestDebug] %s : %s"), *Id, CPQuestDebug::StateToString(QM->GetQuestState(FName(*Id))));
		}
	}));

// 퀘스트 진행 전체 초기화 (상태·스토리 단계·발견·힌트)
static FAutoConsoleCommandWithWorldAndArgs GCPQuestReset(
	TEXT("CP.Quest.Reset"),
	TEXT("Usage: CP.Quest.Reset"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
	{
		if (UQuestManager* QM = CPQuestDebug::GetQuestManager(World))
		{
			QM->ResetData();
			UE_LOG(LogTemp, Log, TEXT("[QuestDebug] 퀘스트 진행 초기화 (레벨 재진입 시 NPC 교대 상태 갱신)"));
		}
	}));

#endif
