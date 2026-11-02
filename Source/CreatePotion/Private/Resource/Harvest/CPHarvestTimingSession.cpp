#include "Resource/Harvest/CPHarvestTimingSession.h"

void UCPHarvestTimingSession::Initialize(const FCPHarvestTimingSettings& InSettings)
{
	Settings = InSettings;
	Elapsed = 0.0;
	CursorPosition = 0.f;
}

void UCPHarvestTimingSession::Begin(bool bInteractionKeyHeld)
{
	if (HasBegun()) return;
	
	Super::Begin(bInteractionKeyHeld);
	
	bWaitingForInteractionRelease = bInteractionKeyHeld;
}

void UCPHarvestTimingSession::Advance(float DeltaSeconds)
{
	if (!HasBegun() || IsFinished()) return;
	
	Elapsed += FMath::Max(0.f, DeltaSeconds);
	const double Travel = FMath::Fmod(Elapsed * Settings.CursorSpeed, 2.0);
	CursorPosition = static_cast<float>(Travel <= 1.0 ? Travel : 2.0 - Travel);
}

void UCPHarvestTimingSession::HandleInput(const FCPInteractionInput& Input)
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
	
	if (Input.Type == ECPInteractionInputType::Wheel || !Input.bIsInteractionKey)
	{
		Finish(ECPInteractionOutcome::Failure, ECPInteractionEndReason::WrongInput);
		return;
	}
	
	if (bWaitingForInteractionRelease) return;
	
	const bool bInside = CursorPosition >= Settings.SuccessMin
		&& CursorPosition <= Settings.SuccessMax;
	Finish(bInside ? ECPInteractionOutcome::Success : ECPInteractionOutcome::Failure,
		bInside ? ECPInteractionEndReason::None : ECPInteractionEndReason::TimingMiss);
}
FCPHarvestSessionView UCPHarvestTimingSession::GetView() const
{
	FCPHarvestSessionView View;
	View.Method = ECPHarvestMethod::Timing;
	View.Cursor = CursorPosition;
	View.ZoneMin = Settings.SuccessMin;
	View.ZoneMax = Settings.SuccessMax;
	
	return View;
}