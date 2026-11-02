#include "Resource/Harvest/CPHarvestSustainSession.h"

void UCPHarvestSustainSession::Initialize(const FCPHarvestSustainSettings& InSettings)
{
    Settings = InSettings;
    Elapsed = 0.0;
    CursorPosition = Settings.ZoneCenter;
    CursorVelocity = 0.f;
    ContinuousHoldTime = 0.f;
}

void UCPHarvestSustainSession::Begin(bool bInteractionKeyHeld)
{
    if (HasBegun()) return;
    
    Super::Begin(bInteractionKeyHeld);
    bInteractionHeld = bInteractionKeyHeld;
}

float UCPHarvestSustainSession::GetZoneCenter() const
{
    return Settings.ZoneCenter + Settings.ZoneMoveAmplitude
        * static_cast<float>(FMath::Sin(2.0 * PI * Elapsed / Settings.ZonePeriod));
}

void UCPHarvestSustainSession::Step(float DeltaSeconds)
{
    Elapsed += DeltaSeconds;
    const float Acceleration = (bInteractionHeld ? Settings.UpwardAcceleration : 0.f)
        - Settings.Gravity;
    CursorVelocity = FMath::Clamp(CursorVelocity + Acceleration * DeltaSeconds,
        -Settings.MaxSpeed, Settings.MaxSpeed);
    CursorPosition += CursorVelocity * DeltaSeconds;
    
    if (CursorPosition < 0.f)
    {
        CursorPosition = 0.f;
        CursorVelocity = FMath::Max(0.f, CursorVelocity);
    }
    
    if (CursorPosition > 1.f)
    {
        CursorPosition = 1.f;
        CursorVelocity = FMath::Min(0.f, CursorVelocity);
    }
    
    const bool bInside = FMath::Abs(CursorPosition - GetZoneCenter()) <= Settings.ZoneHalfSize;
    ContinuousHoldTime = bInside ? ContinuousHoldTime + DeltaSeconds : 0.f;
    
    if (ContinuousHoldTime >= Settings.RequiredHoldTime)
        Finish(ECPInteractionOutcome::Success, ECPInteractionEndReason::None);
}

void UCPHarvestSustainSession::Advance(float DeltaSeconds)
{
    if (!HasBegun() || IsFinished()) return;
    
    double Remaining = FMath::Max(0.f, DeltaSeconds);
    
    while (Remaining > 0.0 && !IsFinished())
    {
        const double StepSeconds = FMath::Min(Remaining, 1.0 / 240.0);
        Step(static_cast<float>(StepSeconds));
        Remaining -= StepSeconds;
    }
}

void UCPHarvestSustainSession::HandleInput(const FCPInteractionInput& Input)
{
    if (!HasBegun() || IsFinished()) return;
    
    if (Input.Type == ECPInteractionInputType::Released)
    {
        if (Input.bIsInteractionKey) bInteractionHeld = false;
        return;
    }
    
    if (Input.bIsRepeated) return;
    
    if (Input.Key == EKeys::Escape)
    {
        Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::Escape);
        return;
    }
    
    if (Input.Type == ECPInteractionInputType::Wheel || !Input.bIsInteractionKey)
    {
        Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::WrongInput);
        return;
    }
    
    bInteractionHeld = true;
}

FCPHarvestSessionView UCPHarvestSustainSession::GetView() const
{
    FCPHarvestSessionView View;
    View.Method = ECPHarvestMethod::Sustain;
    View.Cursor = CursorPosition;
    const float Center = GetZoneCenter();
    View.ZoneMin = Center - Settings.ZoneHalfSize;
    View.ZoneMax = Center + Settings.ZoneHalfSize;
    View.Progress = FMath::Clamp(ContinuousHoldTime / Settings.RequiredHoldTime, 0.f, 1.f);
    
    return View;
}