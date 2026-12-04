#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Resource/CPResourceType.h"
#include "CPFieldStateIdComponent.generated.h"

class UCPResourceStateSubsystem;

// 맵에 놓인 필드 액터의 저장 키를 만든다. 액터마다 고유 Id를 두고, 복제하면 새로 만든다.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CREATEPOTION_API UCPFieldStateIdComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCPFieldStateIdComponent();

	// 현재 레벨과 고유 Id로 상태 키를 만든다. 한 액터의 여러 상태는 SlotIndex로 나눈다.
	FCPResourceNodeKey MakeStateKey(int32 SlotIndex = 0) const;

	// 이 상태가 영구 완료로 기록되어 있는지 확인한다.
	bool IsPermanentlyDone(int32 SlotIndex = 0) const;

	// 이 상태를 영구 완료로 기록한다.
	void MarkPermanentlyDone(int32 SlotIndex = 0) const;

protected:
	// 맵에 처음 놓을 때 Id를 만든다.
	virtual void OnComponentCreated() override;

	// 이미 놓인 액터에 이 컴포넌트가 새로 생긴 경우 에디터에서 Id를 채운다.
	virtual void OnRegister() override;

#if WITH_EDITOR
	// 복제한 액터가 원본과 같은 Id를 쓰지 않게 새로 만든다.
	virtual void PostEditImport() override;
#endif

private:
	// 게임 인스턴스의 상태 서브시스템을 찾는다.
	UCPResourceStateSubsystem* GetStateSubsystem() const;

	// 저장 키로 쓰는 액터 고유 Id
	UPROPERTY(VisibleAnywhere, Category = "Field|State")
	FGuid StateId;
};
