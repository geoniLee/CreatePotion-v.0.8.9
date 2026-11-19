#pragma once

#include "GameFramework/CharacterMovementComponent.h"

class UBrainComponent;
class UStaticMesh;

// Each active ability owns its own snapshot of the movement, animation and optional AI pause.
struct FCPFrozenBody
{
	void Freeze(ACharacter& Character, UStaticMesh* IceMesh);
	void PauseAI(ACharacter& Character);
	void Release(bool bResumeMovement);

private:
	TWeakObjectPtr<ACharacter> FrozenCharacter;
	TWeakObjectPtr<UBrainComponent> PausedBrain;
	TWeakObjectPtr<UStaticMeshComponent> IceShell;
	TArray<TWeakObjectPtr<USkeletalMeshComponent>> PausedMeshes;
	EMovementMode PreviousMode = MOVE_None;
	uint8 PreviousCustomMode = 0;
};
