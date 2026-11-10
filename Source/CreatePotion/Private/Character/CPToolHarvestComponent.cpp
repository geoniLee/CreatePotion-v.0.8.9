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
    AttackContext = NewObject<UInputMappingContext>(this);
    AttackAction = NewObject<UInputAction>(this);
    AttackAction->ValueType = EInputActionValueType::Boolean;
    AttackAction->bConsumeInput = true;
    AttackContext->MapKey(AttackAction, EKeys::LeftMouseButton);
    BindingHandles.Add(Input->BindAction(AttackAction, ETriggerEvent::Started,
        this, &UCPToolHarvestComponent::AttackPressed).GetHandle());
    BindingHandles.Add(Input->BindAction(AttackAction, ETriggerEvent::Completed,
        this, &UCPToolHarvestComponent::AttackReleased).GetHandle());
    BindingHandles.Add(Input->BindAction(AttackAction, ETriggerEvent::Canceled,
        this, &UCPToolHarvestComponent::AttackReleased).GetHandle());
    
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
    {
        if (SelectContext) Subsystem->RemoveMappingContext(SelectContext);
        if (AttackContext) Subsystem->RemoveMappingContext(AttackContext);
    }
    
    if (UEnhancedInputComponent* Input = BoundInput.Get())
        for (uint32 Handle : BindingHandles) Input->RemoveBindingByHandle(Handle);
    
    BindingHandles.Reset();
    SelectActions.Reset();
    SelectContext = nullptr;
    AttackContext = nullptr;
    AttackAction = nullptr;
    BoundController.Reset();
    BoundInput.Reset();
    BoundSubsystem.Reset();
    bAttackMappingAdded = false;
}

void UCPToolHarvestComponent::SetAttackMapping(bool bEnabled)
{
    UEnhancedInputLocalPlayerSubsystem* Subsystem = BoundSubsystem.Get();
    if (!Subsystem || !AttackContext || bEnabled == bAttackMappingAdded) return;
    
    bAttackMappingAdded = bEnabled;
    if (bEnabled) Subsystem->AddMappingContext(AttackContext, 30);
    
    else Subsystem->RemoveMappingContext(AttackContext);
}

void UCPToolHarvestComponent::SelectTool(int32 Index)
{
    if (!CanOperate() || !Tools.IsValidIndex(Index)) return;
    if (EquippedIndex == Index) { UnequipTool(); return; }
    
    const FCPToolHarvestEquipment& Tool = Tools[Index];
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
    
    if (!Mesh || !ToolMesh || Tool.Tool == ECPHarvestTool::None || !Tool.Mesh || !Tool.Montage
        || !Mesh->DoesSocketExist(Tool.Socket) || !FMath::IsFinite(Tool.Damage) || Tool.Damage <= 0.f
        || !FMath::IsFinite(Tool.Reach) || Tool.Reach <= 0.f
        || !FMath::IsFinite(Tool.RepeatInterval) || Tool.RepeatInterval <= 0.f) return;
    
    UnequipTool();
    EquippedIndex = Index;
    ToolMesh->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Tool.Socket);
    ToolMesh->SetStaticMesh(Tool.Mesh);
    ToolMesh->SetHiddenInGame(false);
    SetAttackMapping(true);
}

void UCPToolHarvestComponent::AttackPressed()
{
    if (bRequireRelease || !HasEquippedTool() || !CanOperate()) return;
    
    bAttackHeld = true;
    TryStartSwing();
}

void UCPToolHarvestComponent::AttackReleased()
{
    bAttackHeld = false;
    bRequireRelease = false;
}

void UCPToolHarvestComponent::TryStartSwing()
{
    if (!bAttackHeld || IsSwinging() || !Tools.IsValidIndex(EquippedIndex) || !CanOperate()
       || GetWorld()->GetTimeSeconds() < NextSwingAt) return;

    const FCPToolHarvestEquipment Tool = Tools[EquippedIndex];
    const UCPInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UCPInteractionComponent>();
    AActor* TargetActor = Interaction ? Interaction->GetCurrentTarget() : nullptr;
    UCPHarvestComponent* Harvest = IsValid(TargetActor)
        ? TargetActor->FindComponentByClass<UCPHarvestComponent>() : nullptr;
    if (!CanUseToolOn(Harvest))
    {
        bAttackHeld = false;
        return;
    }

    ACharacter* Character = Cast<ACharacter>(GetOwner());
    USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    if (!Anim || !Tool.Montage)
    {
        bAttackHeld = false;
        return;
    }

    const TWeakObjectPtr<UCPHarvestComponent> SelectedTarget(Harvest);
    const uint32 SelectedRevision = Harvest->GetResourceRevision();
    const float Duration = Anim->Montage_Play(Tool.Montage, 1.f,
        EMontagePlayReturnType::MontageLength, 0.f, false);
    FAnimMontageInstance* Instance = Anim->GetActiveInstanceForMontage(Tool.Montage);
    if (Duration <= 0.f || !Instance)
    {
        bAttackHeld = false;
        return;
    }

    SwingTarget = SelectedTarget;
    SwingTargetRevision = SelectedRevision;
    SwingMesh = Mesh;
    SwingAnim = Anim;
    MontageInstanceId = Instance->GetInstanceID();
    bHitConsumed = false;
    NextSwingAt = GetWorld()->GetTimeSeconds() + Tool.RepeatInterval;
    SwingDeadline = GetWorld()->GetTimeSeconds() + Duration + 2.;
    FOnMontageBlendingOutStarted BlendDelegate;
    BlendDelegate.BindUObject(this, &UCPToolHarvestComponent::HandleSwingBlendOut, MontageInstanceId);
    Anim->Montage_SetBlendingOutDelegate(BlendDelegate, Tool.Montage);
}

void UCPToolHarvestComponent::HandleSwingBlendOut(UAnimMontage* Montage, bool bInterrupted, int32 InstanceId)
{
    if (InstanceId != MontageInstanceId) return;
    
    bHitConsumed = true;
    
    if (bInterrupted) CancelSwing();
}

void UCPToolHarvestComponent::CancelSwing()
{
    bAttackHeld = false;
    bRequireRelease = true;
    bHitConsumed = true;
    const int32 OldId = MontageInstanceId;
    MontageInstanceId = INDEX_NONE;
    SwingTarget.Reset();
    SwingTargetRevision = 0;
    
    if (UAnimInstance* Anim = SwingAnim.Get())
        if (FAnimMontageInstance* Instance = Anim->GetMontageInstanceForID(OldId))
            Instance->Stop(FAlphaBlend(0.1f), true);
    
    SwingMesh.Reset();
    SwingAnim.Reset();
}

void UCPToolHarvestComponent::UnequipTool()
{
    CancelSwing();
    EquippedIndex = INDEX_NONE;
    SetAttackMapping(false);
    
    if (ToolMesh) { ToolMesh->SetHiddenInGame(true); ToolMesh->SetStaticMesh(nullptr); }
}

void UCPToolHarvestComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    
    if (!BindInputIfNeeded()) return;
    
    APlayerController* PC = BoundController.Get();
    
    if (!CanOperate()) { CancelSwing(); return; }
    
    if (HasMovementInputOrMotion())
    {
        if (IsSwinging() || bAttackHeld) CancelSwing();
        return;
    }
    
    if (!PC->IsInputKeyDown(EKeys::LeftMouseButton))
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
        }
        
        else if (Instance->IsStopped())
        {
            bHitConsumed = true;
            // 정상 블렌드아웃도 IsStopped이므로 인스턴스 소멸까지 반복 대기.
        }
        
        if (GetWorld()->GetTimeSeconds() > SwingDeadline && IsSwinging()) CancelSwing();
    }
    
    TryStartSwing();
}

void UCPToolHarvestComponent::ApplySwingHit(USkeletalMeshComponent* SourceMesh, int32 SourceInstanceId)
{
    if (!IsSwinging() || SourceInstanceId != MontageInstanceId || SourceMesh != SwingMesh.Get()
        || bHitConsumed || !Tools.IsValidIndex(EquippedIndex) || !CanOperate()) return;
    
    if (HasMovementInputOrMotion())
    {
        CancelSwing();
        return;
    }

    UAnimInstance* Anim = SwingAnim.Get();
    FAnimMontageInstance* Instance = Anim ? Anim->GetMontageInstanceForID(MontageInstanceId) : nullptr;
    if (!Instance || Instance->IsStopped()) return;

    bHitConsumed = true;
    UCPHarvestComponent* Harvest = SwingTarget.Get();
    if (!IsValid(Harvest) || Harvest->GetResourceRevision() != SwingTargetRevision) return;

    const FCPToolHarvestEquipment Tool = Tools[EquippedIndex];
    const UCPInteractionComponent* Interaction = GetOwner()->FindComponentByClass<UCPInteractionComponent>();
    if (!Interaction || !Interaction->CanReachToolTarget(Harvest->GetOwner(), Tool.Reach)
        || !Harvest->CanReceiveToolHit(Tool.Tool, Tool.Damage)) return;

    Harvest->ApplyToolHit(GetOwner(), Tool.Tool, Tool.Damage);
}

bool UCPToolHarvestComponent::CanUseToolOn(const UCPHarvestComponent* Target) const
{
    if (!IsValid(Target) || !Tools.IsValidIndex(EquippedIndex)
    || !CanOperate() || HasMovementInputOrMotion()) return false;

    const FCPToolHarvestEquipment& Tool = Tools[EquippedIndex];
    const ACharacter* Character = Cast<ACharacter>(GetOwner());
    const USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
    if (!IsValid(Mesh) || !Mesh->GetAnimInstance() || !IsValid(Tool.Mesh)
        || !IsValid(Tool.Montage) || !Mesh->DoesSocketExist(Tool.Socket)
        || !FMath::IsFinite(Tool.RepeatInterval) || Tool.RepeatInterval <= 0.f) return false;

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

void UCPToolHarvestComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    UnequipTool();
    ReleaseInput();
    
    if (ToolMesh) { ToolMesh->DestroyComponent(); ToolMesh = nullptr; }
    
    Super::EndPlay(Reason);
}
