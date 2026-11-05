#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "CPAnimNotify_ToolHarvestHit.generated.h"

// 도구 몽타주의 타격 시점과 인스턴스를 플레이어 컴포넌트로 전달
UCLASS()
class CREATEPOTION_API UCPAnimNotify_ToolHarvestHit : public UAnimNotify
{
	GENERATED_BODY()

public:
	UCPAnimNotify_ToolHarvestHit();

	virtual void BranchingPointNotify(FBranchingPointNotifyPayload& Payload) override;
};