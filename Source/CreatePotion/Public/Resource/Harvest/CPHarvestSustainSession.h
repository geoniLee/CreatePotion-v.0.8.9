#pragma once
#include "CoreMinimal.h"
#include "Interaction/CPInteractionSession.h"
#include "Resource/Harvest/CPHarvestProfile.h"
#include "CPHarvestSustainSession.generated.h"

UCLASS()
class CREATEPOTION_API UCPHarvestSustainSession : public UCPInteractionSession
{
	GENERATED_BODY()
	
public:
	void Initialize(const FCPHarvestSustainSettings& InSettings);
	
	virtual void Begin(bool bInteractionKeyHeld) override;
	virtual void Advance(float DeltaSeconds) override;
	virtual void HandleInput(const FCPInteractionInput& Input) override;
	virtual FCPHarvestSessionView GetView() const override;
	
private:
	void Step(float DeltaSeconds);
	float GetZoneCenter() const;
	
	FCPHarvestSustainSettings Settings;
	double Elapsed = 0.0;
	float CursorPosition = 0.5f;
	float CursorVelocity = 0.f;
	float ContinuousHoldTime = 0.f;
	bool bInteractionHeld = false;
};