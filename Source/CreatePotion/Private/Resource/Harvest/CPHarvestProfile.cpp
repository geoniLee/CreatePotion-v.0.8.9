#include "Resource/Harvest/CPHarvestProfile.h"

bool UCPHarvestProfile::IsValidProfile(FString& OutError) const
{
	OutError.Reset();
	
	auto Fail = [&OutError](const TCHAR* Message)
	{
		OutError = Message;
		return false;
	};
	
	auto Positive = [](float Value)
	{
		return FMath::IsFinite(Value) && Value > 0.f;
	};
	
	if (!FMath::IsFinite(PreparationDuration) || PreparationDuration < 0.f)
	{
		return Fail(TEXT("PreparationDuration must be finite and >= 0."));
	}

	switch (Method)
	{
	case ECPHarvestMethod::Timing:
		if (!Positive(Timing.CursorSpeed)
			|| !FMath::IsFinite(Timing.SuccessMin)
			|| !FMath::IsFinite(Timing.SuccessMax)
			|| Timing.SuccessMin < 0.f || Timing.SuccessMax > 1.f
			|| Timing.SuccessMin >= Timing.SuccessMax)
			return Fail(TEXT("Invalid Timing speed or success range."));
		return true;
		
	case ECPHarvestMethod::Sequence:
		if (Sequence.Length < 1 || Sequence.Length > 5 || !Positive(Sequence.TimeLimit))
			return Fail(TEXT("Sequence Length must be 1..5 and TimeLimit must be finite and > 0."));
		return true;
		
	case ECPHarvestMethod::Sustain:
		if (!Positive(Sustain.Gravity) || !Positive(Sustain.UpwardAcceleration)
			|| Sustain.UpwardAcceleration <= Sustain.Gravity
			|| !Positive(Sustain.MaxSpeed) || !Positive(Sustain.RequiredHoldTime)
			|| !Positive(Sustain.ZoneHalfSize) || !Positive(Sustain.ZonePeriod)
			|| !FMath::IsFinite(Sustain.ZoneCenter)
			|| !FMath::IsFinite(Sustain.ZoneMoveAmplitude)
			|| Sustain.ZoneMoveAmplitude < 0.f
			|| Sustain.ZoneCenter - Sustain.ZoneMoveAmplitude - Sustain.ZoneHalfSize < 0.f
			|| Sustain.ZoneCenter + Sustain.ZoneMoveAmplitude + Sustain.ZoneHalfSize > 1.f)
			return Fail(TEXT("Invalid Sustain acceleration, time or zone bounds."));
		return true;
	}
	return Fail(TEXT("Unknown harvest method."));
}