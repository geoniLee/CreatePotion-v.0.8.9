#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "CPInteractionSessionTypes.generated.h"

UENUM(BlueprintType)
enum class ECPHarvestMethod : uint8 { Timing, Sequence, Sustain };

UENUM(BlueprintType)
enum class ECPInteractionPhase : uint8 { Idle, Preparing, Running, Resolving };

UENUM(BlueprintType)
enum class ECPInteractionOutcome : uint8 { Success, Failure, Cancelled };

UENUM(BlueprintType)
enum class ECPInteractionEndReason : uint8
{
	None, TimingMiss, WrongInput, Escape, TargetLost, Interrupted, CommitFailed, TimeExpired
};

enum class ECPInteractionInputType : uint8 { Pressed, Released, Wheel };

struct FCPInteractionInput
{
	FKey Key;
	ECPInteractionInputType Type = ECPInteractionInputType::Pressed;
	bool bIsRepeated = false;
	bool bIsInteractionKey = false;
};

USTRUCT(BlueprintType)
struct FCPInteractionResult
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	ECPInteractionOutcome Outcome = ECPInteractionOutcome::Failure;
	
	UPROPERTY(BlueprintReadOnly)
	ECPInteractionEndReason Reason = ECPInteractionEndReason::None;
};

USTRUCT(BlueprintType)
struct FCPHarvestSessionView
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	ECPHarvestMethod Method = ECPHarvestMethod::Timing;
	
	UPROPERTY(BlueprintReadOnly)
	ECPInteractionPhase Phase = ECPInteractionPhase::Idle;
	
	UPROPERTY(BlueprintReadOnly)
	float Cursor = 0.f;
	
	UPROPERTY(BlueprintReadOnly)
	float ZoneMin = 0.f;
	
	UPROPERTY(BlueprintReadOnly)
	float ZoneMax = 1.f;
	
	UPROPERTY(BlueprintReadOnly)
	float Progress = 0.f;
	
	UPROPERTY(BlueprintReadOnly)
	float PreparationRemaining = 0.f;
	
	UPROPERTY(BlueprintReadOnly)
	bool bWaitingForOtherKeys = false;
	
	UPROPERTY(BlueprintReadOnly)
	TArray<FKey> Keys;
	
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentIndex = 0;
	
	UPROPERTY(BlueprintReadOnly)
	float TimeRemaining = 0.f;
};