#include "Resource/Harvest/CPHarvestSequenceSession.h"
#include "Misc/Guid.h"

void UCPHarvestSequenceSession::Initialize(const FCPHarvestSequenceSettings& InSettings)
{
    static const FKey Allowed[] = { EKeys::Q, EKeys::W, EKeys::E, EKeys::R,
        EKeys::A, EKeys::S, EKeys::D, EKeys::F };
    FRandomStream Random(static_cast<int32>(FGuid::NewGuid().A));
    Sequence.Reset();
    CurrentIndex = 0;
    TimeLimit = InSettings.TimeLimit;
    Elapsed = 0.0;
    
    for (int32 Index = 0; Index < InSettings.Length; ++Index)
        Sequence.Add(Allowed[Random.RandRange(0, UE_ARRAY_COUNT(Allowed) - 1)]);
}

void UCPHarvestSequenceSession::Begin(bool bInteractionKeyHeld)
{
    if (HasBegun()) return;
    
    Super::Begin(bInteractionKeyHeld);
    bWaitingForInteractionRelease = bInteractionKeyHeld;
}

void UCPHarvestSequenceSession::Advance(float DeltaSeconds)
{
    if (!HasBegun() || IsFinished()) return;
    
    Elapsed += FMath::Max(0.f, DeltaSeconds);
    
    if (Elapsed >= static_cast<double>(TimeLimit))
        Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::TimeExpired);
}

void UCPHarvestSequenceSession::HandleInput(const FCPInteractionInput& Input)
{
    if (!HasBegun() || IsFinished()) return;
    
    if (Input.Type == ECPInteractionInputType::Released)
    {
        if (Input.bIsInteractionKey) bWaitingForInteractionRelease = false;
        return;
    }
    
    if (Input.bIsRepeated) return;
    
    if (Input.Key == EKeys::Escape)
    {
        Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::Escape);
        return;
    }
    
    if (Input.Type == ECPInteractionInputType::Wheel)
    {
        Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::WrongInput);
        return;
    }
    
    if (Input.bIsInteractionKey && bWaitingForInteractionRelease) return;
    
    if (!Sequence.IsValidIndex(CurrentIndex) || Input.Key != Sequence[CurrentIndex])
    {
        Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::WrongInput);
        return;
    }
    
    ++CurrentIndex;
    
    if (CurrentIndex == Sequence.Num())
        Finish(ECPInteractionOutcome::Success, ECPInteractionEndReason::None);
}

FCPHarvestSessionView UCPHarvestSequenceSession::GetView() const
{
    FCPHarvestSessionView View;
    View.Method = ECPHarvestMethod::Sequence;
    View.Keys = Sequence;
    View.CurrentIndex = CurrentIndex;
    View.TimeRemaining = static_cast<float>(FMath::Max(0.0, static_cast<double>(TimeLimit) - Elapsed));
    
    return View;
}