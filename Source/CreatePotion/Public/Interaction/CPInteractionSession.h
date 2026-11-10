#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Interaction/CPInteractionSessionTypes.h"
#include "CPInteractionSession.generated.h"

UCLASS(Abstract)
class CREATEPOTION_API UCPInteractionSession : public UObject
{
	GENERATED_BODY()
	
public:
	virtual void Begin(bool bInteractionKeyHeld) { bBegun = true; }
	virtual void Advance(float DeltaSeconds) {}
	virtual void HandleInput(const FCPInteractionInput& Input) {}
	virtual FCPHarvestSessionView GetView() const { return {}; }
	
	bool IsFinished() const { return bFinished; }
	const FCPInteractionResult& GetResult() const { return Result; }
	
protected:
	bool HasBegun() const { return bBegun; }
	void Finish(ECPInteractionOutcome Outcome, ECPInteractionEndReason Reason)
	{
		if (bFinished) return;
		bFinished = true;
		Result.Outcome = Outcome;
		Result.Reason = Reason;
	}
	
private:
	bool bBegun = false;
	bool bFinished = false;
	FCPInteractionResult Result;
};