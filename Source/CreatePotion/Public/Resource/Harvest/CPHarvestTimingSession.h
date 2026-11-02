#pragma once
#include "CoreMinimal.h"
#include "Interaction/CPInteractionSession.h"
#include "Resource/Harvest/CPHarvestProfile.h"
#include "CPHarvestTimingSession.generated.h"

UCLASS()
class CREATEPOTION_API UCPHarvestTimingSession : public UCPInteractionSession
{
	GENERATED_BODY()
public:
	void Initialize(const FCPHarvestTimingSettings& InSettings);
	
	virtual void Begin(bool bInteractionKeyHeld) override;
	virtual void Advance(float DeltaSeconds) override;
	virtual void HandleInput(const FCPInteractionInput& Input) override;
	virtual FCPHarvestSessionView GetView() const override;
	
private:
	FCPHarvestTimingSettings Settings;
	double Elapsed = 0.0;
	float CursorPosition = 0.f;
	bool bWaitingForInteractionRelease = false;
};