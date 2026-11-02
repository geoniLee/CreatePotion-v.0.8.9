#include "Resource/Component/CPHarvestComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CPInventoryComponent.h"
#include "Data/CPResourceDefinition.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Templates/UnrealTemplate.h"
#include "Resource/Harvest/CPHarvestProfile.h"
#include "Resource/Harvest/CPHarvestTimingSession.h"
#include "Resource/Harvest/CPHarvestSequenceSession.h"
#include "Resource/Harvest/CPHarvestSustainSession.h"
#include "Resource/System/CPObjectPoolSubsystem.h"
#include "Resource/System/CPResourceStateSubsystem.h"

UCPHarvestComponent::UCPHarvestComponent() {}

void UCPHarvestComponent::Initialize(const FCPResourceNodeKey& InNodeKey,
    UCPResourceDefinition* InDefinition, int32 InHarvestMultiplier,
    UCPHarvestProfile* InRuntimeProfile, bool bInVineProtected)
{
    ++ResourceRevision;
    NodeKey = InNodeKey;
    ResourceDefinition = InDefinition;
    RuntimeHarvestProfile = InRuntimeProfile;
    bVineProtected = bInVineProtected;
    HarvestMultiplier = FMath::Max(1, InHarvestMultiplier);
    bHarvestCommitted = false;
    TargetName = NAME_None;
    InteractionPrompt = FText::GetEmpty();
    InteractionDuration = 0.f;
    
    if (IsValid(ResourceDefinition) && IsValid(ResourceDefinition->HarvestData.HarvestedItem))
    {
        TargetName = FName(*ResourceDefinition->HarvestData.HarvestedItem->DisplayName.ToString());
        InteractionDuration = ResourceDefinition->HarvestData.HarvestDuration;
    }
    
    RefreshUI();
}

void UCPHarvestComponent::BeginFocus(AActor* Interactor)
{
    if (CanInteract() && IsValid(ResourceDefinition->HarvestData.HarvestedItem))
        InteractionPrompt = FText::FromString(TEXT("채집하기"));
    
    Super::BeginFocus(Interactor);
}

bool UCPHarvestComponent::CanInteract() const
{
    if (bHarvestCommitted || bCommitInProgress || !IsValid(ResourceDefinition)
        || !IsValid(ResourceDefinition->HarvestData.HarvestedItem)) return false;
    
    const int64 Count = static_cast<int64>(ResourceDefinition->HarvestData.HarvestAmount)
        * HarvestMultiplier;
    
    if (Count <= 0 || Count > MAX_int32) return false;
    if (bVineProtected)
    {
        UWorld* World = GetWorld();
        UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
        UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
        const FCPResourceNodeState* State = StateSubsystem ? StateSubsystem->FindState(NodeKey) : nullptr;
        
        if (!State || !State->bVineCleared) return false;
    }
    
    return true;
}

void UCPHarvestComponent::BeginTimeInteraction(AActor* Interactor)
{
    Super::BeginTimeInteraction(Interactor);
    
    if (!IsValid(Interactor) || !CanInteract()) return;
    
    PlayHarvestPresentation(Interactor);
}

void UCPHarvestComponent::StopHarvestPresentation(AActor* Interactor)
{
    USkeletalMeshComponent* Mesh = IsValid(Interactor)
        ? Interactor->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    
    if (Anim && HarvestMontage && Anim->Montage_IsPlaying(HarvestMontage))
        Anim->Montage_Stop(0.1f, HarvestMontage);
}

void UCPHarvestComponent::PlayHarvestPresentation(AActor* Interactor)
{
    if (!IsValid(Interactor) || !IsValid(GetOwner())) return;
    
    if (IsValid(HarvestSound))
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), HarvestSound, GetOwner()->GetActorLocation());
    
    USkeletalMeshComponent* Mesh = Interactor->FindComponentByClass<USkeletalMeshComponent>();
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    
    if (Anim && HarvestMontage) Anim->Montage_Play(HarvestMontage);
}

bool UCPHarvestComponent::TryInteract(AActor* Interactor)
{
    if (!IsValid(Interactor) || !CanInteract() || !Super::TryInteract(Interactor)) return false;
    
    UWorld* World = GetWorld();
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    UCPInventoryComponent* Inventory = Interactor->FindComponentByClass<UCPInventoryComponent>();
    UCPResourceStateSubsystem* State = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
    UCPTimeSubsystem* Time = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
    UCPObjectPoolSubsystem* Pool = World ? World->GetSubsystem<UCPObjectPoolSubsystem>() : nullptr;
    
    if (!Inventory || !State || !Time || !Pool || !IsValid(GetOwner())) return false;

    TGuardValue<bool> CommitGuard(bCommitInProgress, true);
    UCPForageableItemData* Item = ResourceDefinition->HarvestData.HarvestedItem;
    const int32 Count = static_cast<int32>(static_cast<int64>(ResourceDefinition->HarvestData.HarvestAmount)
        * HarvestMultiplier);
    const FCPResourceNodeKey SavedKey = NodeKey;
    const float SavedRespawn = ResourceDefinition->RespawnDuration;
    const uint32 SavedRevision = ResourceRevision;
    const bool bPlayOnSuccess = UseInteractionSession();
    
    if (!FMath::IsFinite(SavedRespawn) || SavedRespawn < 0.f) return false;
    
    bHarvestCommitted = true;
    const int32 Leftover = Inventory->TryGetItemFromData(Item, Count);
    
    if (Leftover != 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Harvest inventory contract changed: leftover=%d"), Leftover);
        return false;
    }
    
    State->MarkHarvested(SavedKey, SavedRespawn);
    
    if (UCPCodexSubsystem* Codex = GI->GetSubsystem<UCPCodexSubsystem>())
        Codex->RecordForageableEntry(Item);
    
    if (IsValid(this) && ResourceRevision == SavedRevision && IsValid(GetOwner()))
    {
        if (bPlayOnSuccess) PlayHarvestPresentation(Interactor);
        Pool->ReleaseActor(GetOwner());
    }
    
    return true;
}

const UCPHarvestProfile* UCPHarvestComponent::GetHarvestProfile() const
{
    return RuntimeHarvestProfile.Get();
}
bool UCPHarvestComponent::UseInteractionSession() const
{
    return IsValid(GetHarvestProfile());
}
UCPInteractionSession* UCPHarvestComponent::CreateInteractionSession(UObject* SessionOwner,
    AActor* Interactor)
{
    const UCPHarvestProfile* Profile = GetHarvestProfile();
    
    if (!IsValid(SessionOwner) || !IsValid(Interactor) || !CanInteract() || !Profile) return nullptr;
    
    FString Error;
    
    if (!Profile->IsValidProfile(Error))
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid harvest profile %s: %s"), *GetNameSafe(Profile), *Error);
        return nullptr;
    }
    
    switch (Profile->Method)
    {
    case ECPHarvestMethod::Timing:
    {
        auto* Session = NewObject<UCPHarvestTimingSession>(SessionOwner);
        Session->Initialize(Profile->Timing);
            
        return Session;
    }
        
    case ECPHarvestMethod::Sequence:
    {
        auto* Session = NewObject<UCPHarvestSequenceSession>(SessionOwner);
        Session->Initialize(Profile->Sequence);
            
        return Session;
    }
        
    case ECPHarvestMethod::Sustain:
    {
        auto* Session = NewObject<UCPHarvestSustainSession>(SessionOwner);
        Session->Initialize(Profile->Sustain);
            
        return Session;
    }
    }
    
    return nullptr;
}