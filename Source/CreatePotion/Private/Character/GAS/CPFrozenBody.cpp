#include "Character/GAS/CPFrozenBody.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"

void FCPFrozenBody::Freeze(ACharacter& Character, UStaticMesh* IceMesh)
{
	FrozenCharacter = &Character;
	auto* Movement = Character.GetCharacterMovement();
	PreviousMode = Movement->MovementMode;
	PreviousCustomMode = Movement->CustomMovementMode;
	Movement->StopMovementImmediately();
	Movement->DisableMovement();

	UCapsuleComponent* Capsule = Character.GetCapsuleComponent();
	const float CapsuleRadius = Capsule->GetUnscaledCapsuleRadius();
	const FVector CapsuleExtent(CapsuleRadius, CapsuleRadius, Capsule->GetUnscaledCapsuleHalfHeight());
	FBox ShellBounds(-CapsuleExtent, CapsuleExtent);
	TInlineComponentArray<USkeletalMeshComponent*> Meshes(&Character);
	for (USkeletalMeshComponent* Mesh : Meshes)
	{
		// Arms and wide slimes can extend beyond their movement capsule.
		if (Mesh->IsVisible() && !Mesh->bHiddenInGame && Mesh->GetSkeletalMeshAsset())
		{
			const FTransform Relative = Mesh->GetComponentTransform().GetRelativeTransform(Capsule->GetComponentTransform());
			ShellBounds += Mesh->CalcBounds(Relative).GetBox();
		}
		if (!Mesh->bPauseAnims)
		{
			Mesh->bPauseAnims = true;
			PausedMeshes.Add(Mesh);
		}
	}
	auto* Shell = NewObject<UStaticMeshComponent>(&Character);
	Shell->SetupAttachment(Capsule);
	Shell->SetStaticMesh(IceMesh);
	Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shell->SetCanEverAffectNavigation(false);
	Shell->SetCastShadow(false);
	// Imported animation bounds can be several times larger than the visible pose.
	const FVector ShellExtent = ShellBounds.Max.ComponentMax(ShellBounds.Min.GetAbs()).ComponentMin(CapsuleExtent * FVector(1.65f, 1.65f, 1.08f));
	Shell->SetRelativeScale3D(ShellExtent * FVector(1.2f, 1.2f, 1.03f) / IceMesh->GetBounds().BoxExtent);
	Shell->RegisterComponent();
	IceShell = Shell;
}

void FCPFrozenBody::PauseAI(ACharacter& Character)
{
	if (AAIController* AI = Cast<AAIController>(Character.GetController()))
	{
		if (UBrainComponent* Brain = AI->GetBrainComponent(); Brain && Brain->IsRunning() && !Brain->IsPaused())
		{
			PausedBrain = Brain;
			Brain->PauseLogic(TEXT("Frozen"));
		}
	}
}

void FCPFrozenBody::Release(bool bResumeMovement)
{
	if (IceShell.IsValid()) IceShell->DestroyComponent();
	for (const auto& Mesh : PausedMeshes)
	{
		if (Mesh.IsValid()) Mesh->bPauseAnims = false;
	}
	if (ACharacter* Character = FrozenCharacter.Get(); bResumeMovement && IsValid(Character) && !Character->IsActorBeingDestroyed())
	{
		auto* Movement = Character->GetCharacterMovement();
		if (Movement->MovementMode == MOVE_None) Movement->SetMovementMode(PreviousMode, PreviousCustomMode);
		if (PausedBrain.IsValid()) PausedBrain->ResumeLogic(TEXT("Thawed"));
	}
	PausedMeshes.Reset();
	IceShell.Reset();
	PausedBrain.Reset();
	FrozenCharacter.Reset();
}
