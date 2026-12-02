#include "Field/Component/CPFieldStateIdComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Resource/System/CPResourceStateSubsystem.h"

UCPFieldStateIdComponent::UCPFieldStateIdComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FCPResourceNodeKey UCPFieldStateIdComponent::MakeStateKey(int32 SlotIndex) const
{
	FCPResourceNodeKey Key;
	Key.LevelId = FName(UGameplayStatics::GetCurrentLevelName(this, true));
	Key.SpawnerId = StateId;
	Key.SlotIndex = SlotIndex;
	return Key;
}

bool UCPFieldStateIdComponent::IsPermanentlyDone(int32 SlotIndex) const
{
	const UCPResourceStateSubsystem* StateSubsystem = GetStateSubsystem();
	return StateSubsystem && StateSubsystem->IsPermanentlyDone(MakeStateKey(SlotIndex));
}

void UCPFieldStateIdComponent::MarkPermanentlyDone(int32 SlotIndex) const
{
	if (UCPResourceStateSubsystem* StateSubsystem = GetStateSubsystem())
	{
		StateSubsystem->MarkPermanentlyDone(MakeStateKey(SlotIndex));
	}
}

void UCPFieldStateIdComponent::OnComponentCreated()
{
	Super::OnComponentCreated();

	if (!StateId.IsValid())
	{
		StateId = FGuid::NewGuid();
	}
}

void UCPFieldStateIdComponent::OnRegister()
{
	Super::OnRegister();

	const UWorld* World = GetWorld();
	if (!StateId.IsValid() && World && !World->IsGameWorld())
	{
		Modify();
		StateId = FGuid::NewGuid();
	}
}

#if WITH_EDITOR
void UCPFieldStateIdComponent::PostEditImport()
{
	Super::PostEditImport();

	StateId = FGuid::NewGuid();
}
#endif

UCPResourceStateSubsystem* UCPFieldStateIdComponent::GetStateSubsystem() const
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
}
