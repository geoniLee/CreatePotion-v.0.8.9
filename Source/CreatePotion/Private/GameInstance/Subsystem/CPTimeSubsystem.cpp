#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

int32 UCPTimeSubsystem::GetCurrentDay() const
{
	// 하루 = 24시간 = 1440분
	return TotalWorldMinutes / 1440;
}

int64 UCPTimeSubsystem::GetTotalWorldMinutes() const
{
	return TotalWorldMinutes;
}

ECPTimePhase UCPTimeSubsystem::GetCurrentPhase() const
{
	const int32 Minutes = static_cast<int32>(TotalWorldMinutes) % 1440;
	
	constexpr int32 DayStart = 6 * 60;
	constexpr int32 NightStart = 12 * 60;
	constexpr int32 DawnStart = 18 * 60;
	
	if (Minutes < DayStart)
	{
		return ECPTimePhase::Morning;
	}
	
	else if (Minutes < NightStart)
	{
		return ECPTimePhase::Day;
	}
	
	else if (Minutes < DawnStart)
	{
		return ECPTimePhase::Night;
	}

	else
	{
		return ECPTimePhase::Dawn;
	}
}

void UCPTimeSubsystem::LoadSaveData(int64 SavedTotalWorldMinutes)
{
	TotalWorldMinutes = SavedTotalWorldMinutes;
	BroadcastCurrentState();
}

void UCPTimeSubsystem::ResetData()
{
	if (UGameInstance* GI = GetGameInstance()){
		GI->GetTimerManager().ClearTimer(TimeTickHandle);
	}
	
	TotalWorldMinutes = 0;
}

void UCPTimeSubsystem::AdvanceTime(int64 Amount)
{
	const int32 OldDay = GetCurrentDay();
	const ECPTimePhase OldPhase = GetCurrentPhase();
	
	TotalWorldMinutes += Amount;
	
	const int32 NewDay = GetCurrentDay();
	const ECPTimePhase NewPhase = GetCurrentPhase();
	
	OnTimeChanged.Broadcast(TotalWorldMinutes);
	if (OldDay != NewDay) OnDayChanged.Broadcast(NewDay);
	if (OldPhase != NewPhase) OnTimePhaseChanged.Broadcast(NewPhase);
	
	// OnTimePhaseChanged.Broadcast(GetCurrentPhase());
	// 시간 체크용
	// GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Green, FString::Printf(TEXT("%lld"), TotalWorldMinutes));
}

void UCPTimeSubsystem::StartTime()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	
	FTimerManager& TimerManager = GI->GetTimerManager();
	
	if (TimerManager.IsTimerActive(TimeTickHandle)) return;
	
	if (TimerManager.IsTimerPaused(TimeTickHandle))
	{
		TimerManager.UnPauseTimer(TimeTickHandle);
		return;
	}
	
	TimerManager.SetTimer(
		TimeTickHandle,
		this,
		&UCPTimeSubsystem::HandleTimeTick,
		1.f,
		true
	);
	
	BroadcastCurrentState();
}

void UCPTimeSubsystem::PauseTime()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	
	GI->GetTimerManager().PauseTimer(TimeTickHandle);
}

void UCPTimeSubsystem::ResumeTime()
{
	UGameInstance* GI = GetGameInstance();
	if (!GI) return;
	
	GI->GetTimerManager().UnPauseTimer(TimeTickHandle);
}

void UCPTimeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UCPTimeSubsystem::Deinitialize()
{
	UGameInstance* GI = GetGameInstance();
	if (GI)
	{
		GI->GetTimerManager().ClearTimer(TimeTickHandle);
	}
	
	Super::Deinitialize();
}

void UCPTimeSubsystem::HandleTimeTick()
{
	AdvanceTime(1.0);
}

void UCPTimeSubsystem::BroadcastCurrentState()
{
	OnTimeChanged.Broadcast(TotalWorldMinutes);
	OnDayChanged.Broadcast(GetCurrentDay());
	OnTimePhaseChanged.Broadcast(GetCurrentPhase());
}

#if !UE_BUILD_SHIPPING
// 테스트용 콘솔 명령: 게임 시간을 앞으로 건너뛴다
// CP.SkipTime 30m / 1h / 3h / 1.5h / 1d / 90 (단위 없으면 분)
static FAutoConsoleCommandWithWorldAndArgs GCPSkipTimeCommand(
	TEXT("CP.SkipTime"),
	TEXT("게임 시간을 앞으로 건너뜁니다. 사용법: CP.SkipTime <시간> (예: 30m, 1h, 3h, 1.5h, 1d, 단위 없으면 분)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		UCPTimeSubsystem* TimeSubsystem = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
		if (!TimeSubsystem)
		{
			UE_LOG(LogTemp, Warning, TEXT("CP.SkipTime: 게임 실행 중(PIE)에만 쓸 수 있습니다."));
			return;
		}

		// 마지막 글자로 단위를 정한다 (m 분, h 시간, d 일, 없으면 분)
		FString Value = Args.Num() == 1 ? Args[0].TrimStartAndEnd().ToLower() : FString();
		double MinutesPerUnit = 1.0;
		if (Value.EndsWith(TEXT("m")))      { MinutesPerUnit = 1.0;    Value.LeftChopInline(1); }
		else if (Value.EndsWith(TEXT("h"))) { MinutesPerUnit = 60.0;   Value.LeftChopInline(1); }
		else if (Value.EndsWith(TEXT("d"))) { MinutesPerUnit = 1440.0; Value.LeftChopInline(1); }

		const int64 Minutes = Value.IsNumeric() ? FMath::RoundToInt64(FCString::Atod(*Value) * MinutesPerUnit) : 0;
		if (Minutes <= 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("사용법: CP.SkipTime <시간> (예: 30m, 1h, 3h, 1.5h, 1d, 단위 없으면 분)"));
			return;
		}

		TimeSubsystem->AdvanceTime(Minutes);

		const int64 Total = TimeSubsystem->GetTotalWorldMinutes();
		const int32 ClockMinutes = static_cast<int32>(Total % 1440);
		UE_LOG(LogTemp, Log, TEXT("CP.SkipTime: %lld분 건너뜀 → %d일차 %02d:%02d (%s)"),
			Minutes, TimeSubsystem->GetCurrentDay(), ClockMinutes / 60, ClockMinutes % 60,
			*StaticEnum<ECPTimePhase>()->GetNameStringByValue(static_cast<int64>(TimeSubsystem->GetCurrentPhase())));
	}));
#endif
