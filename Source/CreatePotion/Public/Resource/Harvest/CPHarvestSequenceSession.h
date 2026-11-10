#pragma once
#include "CoreMinimal.h"
#include "Interaction/CPInteractionSession.h"
#include "Resource/Harvest/CPHarvestProfile.h"
#include "CPHarvestSequenceSession.generated.h"

UCLASS()
class CREATEPOTION_API UCPHarvestSequenceSession : public UCPInteractionSession
{
	GENERATED_BODY()
	
public:
	void Initialize(const FCPHarvestSequenceSettings& InSettings);
	
	virtual void Begin(bool bInteractionKeyHeld) override;
	virtual void Advance(float DeltaSeconds) override;
	virtual void HandleInput(const FCPInteractionInput& Input) override;
	virtual FCPHarvestSessionView GetView() const override;
	
private:
	TArray<FKey> Sequence;
	int32 CurrentIndex = 0;
	bool bWaitingForInteractionRelease = false;
	float TimeLimit = 5.f;
	double Elapsed = 0.0;
};