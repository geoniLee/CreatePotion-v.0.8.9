#include "Resource/Component/CPHarvestComponent.h"
#include "Components/WidgetComponent.h"
#include "UI/Widgets/Common/Interaction/CPInteractionPromptWidget.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CPInventoryComponent.h"
#include "Data/CPResourceDefinition.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Lab/Actor/CPThrowablePropBase.h"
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
    RuntimeHarvestProfile = IsToolResource() ? nullptr : InRuntimeProfile;
    CurrentResourceHealth = IsToolResource() ? GetResourceMaxHealth() : 0.f;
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
    
    if (IsToolResource())
    {
        InteractionDuration = 0.f;
        UpdateToolPrompt();
    }
    if (InteractionWidgetComp)
        if (UCPInteractionPromptWidget* UI = Cast<UCPInteractionPromptWidget>(InteractionWidgetComp->GetUserWidgetObject()))
            UI->SetInputKeyVisible(!IsToolResource());
    
    RefreshUI();
}

void UCPHarvestComponent::BeginFocus(AActor* Interactor)
{
    if (CanInteract() && IsValid(ResourceDefinition->HarvestData.HarvestedItem))
        InteractionPrompt = FText::FromString(TEXT("채집하기"));
    
    if (IsToolResource()) UpdateToolPrompt();
    
    if (InteractionWidgetComp)
        if (UCPInteractionPromptWidget* UI = Cast<UCPInteractionPromptWidget>(InteractionWidgetComp->GetUserWidgetObject()))
            UI->SetInputKeyVisible(!IsToolResource());
    
    Super::BeginFocus(Interactor);
}

bool UCPHarvestComponent::CanInteract() const
{
    return !IsToolResource() && CanHarvest();
}

bool UCPHarvestComponent::CanHarvest() const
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
    
    return CommitHarvest(Interactor);
}

bool UCPHarvestComponent::CommitHarvest(AActor* Interactor)
{
    if (!IsValid(Interactor) || !CanHarvest()) return false;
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
    
    FCPItemInstance HarvestedInstance;
    HarvestedInstance.SourceItemData = Item;
    
    const int32 Leftover = Inventory->TryGetItemFromInstance(HarvestedInstance, Count);
    
    if (Leftover > 0){
        const TSubclassOf<ACPThrowablePropBase> PropClass = Item->AlchemyPropClass.LoadSynchronous();
        const FVector BaseLocation = Interactor->GetActorLocation() + Interactor->GetActorForwardVector() * 100.f;
        
        for (int32 i = 0; i < Leftover; ++i){
            const FVector SpawnLocation = BaseLocation + 
                FVector(FMath::RandRange(-50.f, 50.f), FMath::RandRange(-50.f, 50.f), 10.f);
            
            ACPThrowablePropBase* DroppedProp = World->SpawnActor<ACPThrowablePropBase>(PropClass, SpawnLocation, FRotator::ZeroRotator);
            if (!DroppedProp) continue;
            DroppedProp->InitializeFromItemData(Item, HarvestedInstance.CurrentEffects);
        }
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
    return !IsToolResource() && IsValid(GetHarvestProfile());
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
bool UCPHarvestComponent::IsToolResource() const
{
    return IsValid(ResourceDefinition) && ResourceDefinition->HarvestRoute == ECPResourceHarvestRoute::Tool;
}

float UCPHarvestComponent::GetResourceMaxHealth() const
{
    if (!IsValid(ResourceDefinition)) return 0.f;
    
    const float Health = ResourceDefinition->ResourceMaxHealth;
    return FMath::IsFinite(Health) && Health > 0.f ? Health : 0.f;
}

float UCPHarvestComponent::CalculateToolDamage(ECPHarvestTool Tool, float BaseDamage) const
{
    if (!IsValid(ResourceDefinition) || !FMath::IsFinite(BaseDamage) || BaseDamage <= 0.f) return 0.f;
    
    // 다른 도구를 쓸 때 데미지 감소가 필요하다면 여기를 바꿀 것.
    return Tool != ECPHarvestTool::None && Tool == ResourceDefinition->RequiredTool ? BaseDamage : 0.f;
}

void UCPHarvestComponent::UpdateToolPrompt()
{
    if (!IsToolResource()) return;
    const TCHAR* ToolName = ResourceDefinition->RequiredTool == ECPHarvestTool::Axe ? TEXT("도끼")
        : ResourceDefinition->RequiredTool == ECPHarvestTool::Pickaxe ? TEXT("곡괭이") : TEXT("설정 오류");
    InteractionPrompt = FText::FromString(FString::Printf(TEXT("좌클릭 · %s · %.0f / %.0f"),
        ToolName, CurrentResourceHealth, GetResourceMaxHealth()));
}

bool UCPHarvestComponent::CanReceiveToolHit(ECPHarvestTool Tool, float BaseDamage) const
{
    return IsToolResource() && CanHarvest()
        && FMath::IsFinite(CurrentResourceHealth) && CurrentResourceHealth > 0.f
        && CalculateToolDamage(Tool, BaseDamage) > 0.f;
}

bool UCPHarvestComponent::ApplyToolHit(AActor* Interactor, ECPHarvestTool Tool, float BaseDamage)
{
    if (!IsValid(Interactor) || !CanReceiveToolHit(Tool, BaseDamage)) return false;
    
    const float Damage = CalculateToolDamage(Tool, BaseDamage);
    if (Damage <= 0.f) return false;
    
    const float Previous = CurrentResourceHealth;
    const uint32 Revision = ResourceRevision;
    CurrentResourceHealth = FMath::Max(0.f, Previous - Damage);
    
    if (CurrentResourceHealth > 0.f)
    {
        UpdateToolPrompt();
        RefreshUI();
        
        return true;
    }
    
    const bool bSuccess = CommitHarvest(Interactor);
    if (!bSuccess && ResourceRevision == Revision && !bHarvestCommitted)
    {
        CurrentResourceHealth = Previous;
        UpdateToolPrompt();
        RefreshUI();
    }
    
    return bSuccess;
}
