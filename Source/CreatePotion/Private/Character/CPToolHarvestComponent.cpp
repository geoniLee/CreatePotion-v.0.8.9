#include "Character/CPToolHarvestComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Character/CPCarryComponent.h"
#include "Character/CPHealthComponent.h"
#include "Character/CPInteractionComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Resource/Component/CPHarvestComponent.h"
#include "UnrealClient.h"
#include "Character/Animation/CPAnimNotify_ToolHarvestHit.h"
#include "GameFramework/CharacterMovementComponent.h"

UCPToolHarvestComponent::UCPToolHarvestComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bTickEvenWhenPaused = true;
}

void UCPToolHarvestComponent::BeginPlay()
{
    Super::BeginPlay();
    
    ToolMesh = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("HarvestToolMesh"));
    GetOwner()->AddInstanceComponent(ToolMesh);
    ToolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ToolMesh->SetGenerateOverlapEvents(false);
    ToolMesh->SetHiddenInGame(true);
    ToolMesh->RegisterComponent();
}

bool UCPToolHarvestComponent::CanOperate() const
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
    const UWorld* World = GetWorld();
    if (!PC || !PC->IsLocalController() || !World || World->IsPaused()
        || PC->bShowMouseCursor || PC->IsMoveInputIgnored()) return false;
    
    const UGameViewportClient* Viewport = World->GetGameViewport();
    if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().IsActive()
        || !Viewport || !Viewport->Viewport || !Viewport->Viewport->HasFocus()) return false;
    
    const UCPHealthComponent* Health = GetOwner()->FindComponentByClass<UCPHealthComponent>();
    if (Health && Health->IsDead()) return false;
    
    const UCPInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UCPInteractionComponent>();
    if (Interaction && (Interaction->IsInteractionBlocked() || Interaction->IsAnyInteractionActive())) return false;
    
    const UCPCarryComponent* Carry = GetOwner()->FindComponentByClass<UCPCarryComponent>();
    
    return !Carry || !Carry->HasHeldProp();
}

bool UCPToolHarvestComponent::BindInputIfNeeded()
{
    APawn* Pawn = Cast<APawn>(GetOwner());
    APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
    UEnhancedInputComponent* Input = PC ? Cast<UEnhancedInputComponent>(PC->InputComponent) : nullptr;
    ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
    UEnhancedInputLocalPlayerSubsystem* Subsystem = Local
        ? Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
    
    if (PC != BoundController.Get() || Input != BoundInput.Get() || Subsystem != BoundSubsystem.Get())
    {
        UnequipTool();
        ReleaseInput();
    }
    
    if (!PC || !PC->IsLocalController() || !Input || !Subsystem) return false;
    if (BoundInput.IsValid()) return true;

    BoundController = PC;
    BoundInput = Input;
    BoundSubsystem = Subsystem;
    SelectContext = NewObject<UInputMappingContext>(this);
    
    for (int32 Index = 0; Index < Tools.Num(); ++Index)
    {
        if (!Tools[Index].EquipKey.IsValid()) continue;
        UInputAction* Action = NewObject<UInputAction>(this);
        Action->ValueType = EInputActionValueType::Boolean;
        Action->bConsumeInput = true;
        SelectActions.Add(Action);
        SelectContext->MapKey(Action, Tools[Index].EquipKey);
        BindingHandles.Add(Input->BindAction(Action, ETriggerEvent::Started,
            this, &UCPToolHarvestComponent::SelectTool, Index).GetHandle());
    }
    
    Subsystem->AddMappingContext(SelectContext, 20);
    return true;
}

void UCPToolHarvestComponent::ReleaseInput()
{
    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = BoundSubsystem.Get())
        if (SelectContext) Subsystem->RemoveMappingContext(SelectContext);
    
    if (UEnhancedInputComponent* Input = BoundInput.Get())
        for (uint32 Handle : BindingHandles) Input->RemoveBindingByHandle(Handle);
    
    BindingHandles.Reset();
    SelectActions.Reset();
    SelectContext = nullptr;
    BoundController.Reset();
    BoundInput.Reset();
    BoundSubsystem.Reset();
}

void UCPToolHarvestComponent::SelectTool(int32 Index)
{
    if (!CanOperate() || !Tools.IsValidIndex(Index)) return;
    if (EquippedIndex == Index) { UnequipTool(); return; }
    
    const FCPToolHarvestEquipment& Tool = Tools[Index];
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
    
    USkeletalMeshComponent* AttachMesh = FindToolAttachMesh(Tool.Socket);
    if (!Mesh || !ToolMesh || Tool.Tool == ECPHarvestTool::None || !Tool.Mesh || !Tool.Montage
        || !AttachMesh || !FMath::IsFinite(Tool.Damage) || Tool.Damage <= 0.f
        || !FMath::IsFinite(Tool.Reach) || Tool.Reach <= 0.f
        || !FMath::IsFinite(Tool.RepeatInterval) || Tool.RepeatInterval <= 0.f) return;
    
    UnequipTool();
    EquippedIndex = Index;
    ToolMesh->AttachToComponent(AttachMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Tool.Socket);
    ToolMesh->SetStaticMesh(Tool.Mesh);
    ToolMesh->SetHiddenInGame(false);
}

bool UCPToolHarvestComponent::TryStartSwing(UCPHarvestComponent* Target)
{
    if (!bAttackHeld || IsSwinging() || !CanUseToolOn(Target)
        || GetWorld()->GetTimeSeconds() < NextSwingAt) return false;

    const FCPToolHarvestEquipment Tool = Tools[EquippedIndex];
    float HitTime = 0.f;
    
    if (!FindHitNotifyTime(Tool.Montage, HitTime)) return false;
    USkeletalMeshComponent* Mesh = FindMontagePlayMesh(Tool.Montage);
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    if (!Anim) return false;

    const TWeakObjectPtr<UCPHarvestComponent> SelectedTarget(Target);
    const uint32 SelectedRevision = Target->GetResourceRevision();
    const float Duration = Anim->Montage_Play(Tool.Montage, 1.f,
        EMontagePlayReturnType::MontageLength, 0.f, false);
    FAnimMontageInstance* Instance = Anim->GetActiveInstanceForMontage(Tool.Montage);
    
    if (Duration <= 0.f || !Instance) return false;

    SwingTarget = SelectedTarget;
    SwingTargetRevision = SelectedRevision;
    SwingMesh = Mesh;
    SwingAnim = Anim;
    MontageInstanceId = Instance->GetInstanceID();
    SwingHitTime = HitTime;
    bHitConsumed = false;
    bUseProgressActive = true;
    NextSwingAt = GetWorld()->GetTimeSeconds() + Tool.RepeatInterval;
    SwingDeadline = GetWorld()->GetTimeSeconds() + Duration + 2.;
    FOnMontageBlendingOutStarted BlendDelegate;
    BlendDelegate.BindUObject(this, &UCPToolHarvestComponent::HandleSwingBlendOut, MontageInstanceId);
    Anim->Montage_SetBlendingOutDelegate(BlendDelegate, Tool.Montage);

    const int32 StartedId = MontageInstanceId;
    OnToolUseStarted.Broadcast();
    
    if (MontageInstanceId != StartedId) return false;
    
    OnToolUseProgress.Broadcast(0.f);
    return MontageInstanceId == StartedId;
}

void UCPToolHarvestComponent::HandleSwingBlendOut(UAnimMontage* Montage, bool bInterrupted, int32 InstanceId)
{
    if (InstanceId != MontageInstanceId) return;
    bHitConsumed = true;
    if (bInterrupted) { CancelSwing(); return; }
    
    if (bUseProgressActive)
    {
        bAttackHeld = false;
        EndUseProgress(false);
        UE_LOG(LogTemp, Warning, TEXT("Tool montage ended its hit window without applying the hit."));
    }
}

void UCPToolHarvestComponent::CancelSwing()
{
    bAttackHeld = false;
    bRequireRelease = true;
    bHitConsumed = true;
    const int32 OldId = MontageInstanceId;
    UAnimInstance* Anim = SwingAnim.Get();
    MontageInstanceId = INDEX_NONE;
    SwingTarget.Reset();
    SwingTargetRevision = 0;
    SwingMesh.Reset();
    SwingAnim.Reset();
    SwingHitTime = 0.f;
    
    if (Anim)
        if (FAnimMontageInstance* Instance = Anim->GetMontageInstanceForID(OldId))
            Instance->Stop(FAlphaBlend(0.1f), true);
    
    EndUseProgress(false);
}

void UCPToolHarvestComponent::UnequipTool()
{
    CancelSwing();
    EquippedIndex = INDEX_NONE;
    
    if (ToolMesh) { ToolMesh->SetHiddenInGame(true); ToolMesh->SetStaticMesh(nullptr); }
}

void UCPToolHarvestComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    
    if (!BindInputIfNeeded()) return;
    if (!CanOperate()) { CancelSwing(); return; }
    if (HasMovementInputOrMotion())
    {
        if (IsSwinging() || bAttackHeld) CancelSwing();
        return;
    }
    
    const UCPInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UCPInteractionComponent>();
    if (!Interaction || !Interaction->IsInteractionInputHeld())
    {
        bRequireRelease = false;
        bAttackHeld = false;
    }

    if (IsSwinging())
    {
        UAnimInstance* Anim = SwingAnim.Get();
        FAnimMontageInstance* Instance = Anim ? Anim->GetMontageInstanceForID(MontageInstanceId) : nullptr;
        if (!Instance)
        {
            MontageInstanceId = INDEX_NONE;
            SwingMesh.Reset();
            SwingAnim.Reset();
            SwingTarget.Reset();
            SwingTargetRevision = 0;
            SwingHitTime = 0.f;
            if (bUseProgressActive)
            {
                bAttackHeld = false;
                EndUseProgress(false);
            }
        }
        else
        {
            if (Instance->IsStopped()) bHitConsumed = true;
            if (bUseProgressActive && !Instance->IsStopped())
                OnToolUseProgress.Broadcast(GetUseProgress());
            if (IsSwinging() && GetWorld()->GetTimeSeconds() > SwingDeadline) CancelSwing();
        }
    }

    if (bAttackHeld && !IsSwinging() && GetWorld()->GetTimeSeconds() >= NextSwingAt)
    {
        AActor* TargetActor = Interaction ? Interaction->GetCurrentTarget() : nullptr;
        UCPHarvestComponent* Target = IsValid(TargetActor)
            ? TargetActor->FindComponentByClass<UCPHarvestComponent>() : nullptr;
        if (!TryStartSwing(Target)) bAttackHeld = false;
    }
}

void UCPToolHarvestComponent::ApplySwingHit(USkeletalMeshComponent* SourceMesh, int32 SourceInstanceId)
{
    if (!IsSwinging() || SourceInstanceId != MontageInstanceId || SourceMesh != SwingMesh.Get()
        || bHitConsumed || !Tools.IsValidIndex(EquippedIndex) || !CanOperate()) return;
    
    if (HasMovementInputOrMotion()) { CancelSwing(); return; }
    
    UAnimInstance* Anim = SwingAnim.Get();
    FAnimMontageInstance* Instance = Anim ? Anim->GetMontageInstanceForID(MontageInstanceId) : nullptr;
    if (!Instance || Instance->IsStopped()) return;

    bHitConsumed = true;
    UCPHarvestComponent* Harvest = SwingTarget.Get();
    if (!IsValid(Harvest) || Harvest->GetResourceRevision() != SwingTargetRevision)
    {
        bAttackHeld = false;
        EndUseProgress(false);
        return;
    }
    
    const FCPToolHarvestEquipment Tool = Tools[EquippedIndex];
    const UCPInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UCPInteractionComponent>();
    if (!Interaction || !Interaction->CanReachToolTarget(Harvest->GetOwner(), Tool.Reach)
        || !Harvest->CanReceiveToolHit(Tool.Tool, Tool.Damage))
    {
        bAttackHeld = false;
        EndUseProgress(false);
        return;
    }

    const int32 HitInstanceId = MontageInstanceId;
    // 손에 든 도구 메시 중심을 기준으로 채집물 표면의 타격 지점을 찾는다
    const FVector ImpactFrom = ToolMesh ? ToolMesh->Bounds.Origin : GetOwner()->GetActorLocation();
    const bool bApplied = Harvest->ApplyToolHit(GetOwner(), Tool.Tool, Tool.Damage, ImpactFrom);
    
    if (MontageInstanceId != HitInstanceId) return;
    if (!bApplied) bAttackHeld = false;
    if (bApplied && bUseProgressActive) OnToolUseProgress.Broadcast(1.f);
    if (MontageInstanceId == HitInstanceId) EndUseProgress(bApplied);
}

bool UCPToolHarvestComponent::BeginToolInteraction(UCPHarvestComponent* Target)
{
    if (IsSwinging() || bAttackHeld || !BindInputIfNeeded() || bRequireRelease) return false;
    if (Tools.IsValidIndex(EquippedIndex))
    {
        float HitTime = 0.f;
        if (!FindHitNotifyTime(Tools[EquippedIndex].Montage, HitTime))
        {
            UE_LOG(LogTemp, Warning, TEXT("Tool montage needs exactly one direct ToolHarvestHit notify."));
            return false;
        }
    }
    
    bAttackHeld = true;
    if (!TryStartSwing(Target)) { bAttackHeld = false; return false; }
    return true;
}

void UCPToolHarvestComponent::ReleaseToolInteraction()
{
    bAttackHeld = false;
    bRequireRelease = false;
}

void UCPToolHarvestComponent::CancelToolInteraction()
{
    CancelSwing();
}

float UCPToolHarvestComponent::GetUseProgress() const
{
    if (!bUseProgressActive || SwingHitTime <= 0.f) return 0.f;
    UAnimInstance* Anim = SwingAnim.Get();
    FAnimMontageInstance* Instance = Anim ? Anim->GetMontageInstanceForID(MontageInstanceId) : nullptr;
    
    return Instance ? FMath::Clamp(Instance->GetPosition() / SwingHitTime, 0.f, 0.99f) : 0.f;
}

bool UCPToolHarvestComponent::FindHitNotifyTime(const UAnimMontage* Montage, float& OutTime) const
{
    OutTime = 0.f;
    if (!IsValid(Montage)) return false;
    
    int32 Count = 0;
    
    for (const FAnimNotifyEvent& Event : Montage->Notifies)
    {
        if (!IsValid(Cast<UCPAnimNotify_ToolHarvestHit>(Event.Notify))) continue;
        ++Count;
        
        const float Time = Event.GetTriggerTime();
        if (Count > 1 || !FMath::IsFinite(Time) || Time <= 0.f
            || Time >= Montage->GetPlayLength()
            || !FMath::IsFinite(Event.NotifyTriggerChance) || Event.NotifyTriggerChance < 1.f) return false;
        OutTime = Time;
    }
    
    return Count == 1;
}

void UCPToolHarvestComponent::EndUseProgress(bool bApplied)
{
    if (!bUseProgressActive) return;
    bUseProgressActive = false;
    OnToolUseFinished.Broadcast(bApplied);
}

bool UCPToolHarvestComponent::CanUseToolOn(const UCPHarvestComponent* Target) const
{
    if (!IsValid(Target) || !Tools.IsValidIndex(EquippedIndex)
        || !CanOperate() || HasMovementInputOrMotion()) return false;
    
    const FCPToolHarvestEquipment& Tool = Tools[EquippedIndex];
    const USkeletalMeshComponent* Mesh = FindMontagePlayMesh(Tool.Montage);
    float HitTime = 0.f;
    
    if (!IsValid(Mesh) || !Mesh->GetAnimInstance() || !IsValid(Tool.Mesh)
        || !IsValid(Tool.Montage) || !FindToolAttachMesh(Tool.Socket)
        || !FMath::IsFinite(Tool.RepeatInterval) || Tool.RepeatInterval <= 0.f
        || !FindHitNotifyTime(Tool.Montage, HitTime)) return false;
    
    const UCPInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UCPInteractionComponent>();
    return Interaction && Target->CanReceiveToolHit(Tool.Tool, Tool.Damage)
        && Interaction->CanReachToolTarget(Target->GetOwner(), Tool.Reach);
}

void UCPToolHarvestComponent::NotifyMovementInput(FVector2D Input)
{
    if (!Input.IsNearlyZero(0.01f) && (IsSwinging() || bAttackHeld)) CancelSwing();
}

bool UCPToolHarvestComponent::HasMovementInputOrMotion() const
{
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!IsValid(Character)) return true;

    if (!Character->GetPendingMovementInputVector().IsNearlyZero(0.01f)
        || !Character->GetLastMovementInputVector().IsNearlyZero(0.01f)
        || !Character->GetVelocity().IsNearlyZero(1.f)) return true;

    const UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
    return Movement && (!Movement->GetCurrentAcceleration().IsNearlyZero(0.01f)
        || Movement->IsFalling());
}

USkeletalMeshComponent* UCPToolHarvestComponent::FindToolAttachMesh(FName Socket) const
{
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    USkeletalMeshComponent* Main = Character ? Character->GetMesh() : nullptr;
    if (!Main) return nullptr;

    TInlineComponentArray<USkeletalMeshComponent*> Meshes(Character);
    for (USkeletalMeshComponent* Candidate : Meshes)
    {
        if (Candidate != Main && Candidate->IsVisible() && Candidate->DoesSocketExist(Socket)) return Candidate;
    }

    return Main->DoesSocketExist(Socket) ? Main : nullptr;
}

USkeletalMeshComponent* UCPToolHarvestComponent::FindMontagePlayMesh(const UAnimMontage* Montage) const
{
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    USkeletalMeshComponent* Main = Character ? Character->GetMesh() : nullptr;
    if (!Main || !Montage) return Main;

    TInlineComponentArray<USkeletalMeshComponent*> Meshes(Character);
    for (USkeletalMeshComponent* Candidate : Meshes)
    {
        const USkeletalMesh* Asset = Candidate->GetSkeletalMeshAsset();
        if (Candidate != Main && Candidate->IsVisible() && Candidate->GetAnimInstance()
            && Asset && Asset->GetSkeleton() == Montage->GetSkeleton()) return Candidate;
    }

    return Main;
}

void UCPToolHarvestComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    UnequipTool();
    ReleaseInput();
    
    if (ToolMesh) { ToolMesh->DestroyComponent(); ToolMesh = nullptr; }
    
    Super::EndPlay(Reason);
}
