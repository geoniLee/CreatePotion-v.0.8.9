
// CPInteractionComponent.cpp

#include "Character/CPInteractionComponent.h"
#include "Character/CPToolHarvestComponent.h"
#include "Camera/CameraComponent.h"
#include "GameCore/Interface/CPHighlightable.h"
#include "HAL/IConsoleManager.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Components/MeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/MeshComponent.h"

#include "EnhancedInputSubsystems.h"	// IMC 바인딩
#include "EnhancedInputComponent.h"		// IA 바인딩
#include "Character/CPHealthComponent.h"
#include "Character/CPPlayerController.h"
#include "Components/CPInteractableComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/CPInteractionInputProcessor.h"
#include "Interaction/CPInteractionSession.h"
#include "Resource/Component/CPHarvestComponent.h"
#include "Resource/Harvest/CPHarvestProfile.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/Interaction/CPHarvestMinigameWidget.h"

// 에디터에서 콘솔창에 cp.Debug.Interaction를 입력해서 Debug On/Off 가능
// cp.Debug.Interaction 1 --> Debug On
// cp.Debug.Interaction 0 --> Debug Off 
static TAutoConsoleVariable<bool> CVarDebugInteraction(
	TEXT("cp.Debug.Interaction"),
	false,
	TEXT("Draw interaction trace debug lines\n")
	TEXT("0: Disabled\n")
	TEXT("1: Enabled"),
	ECVF_Cheat
);

UCPInteractionComponent::UCPInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	InteractionObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	InteractionObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	InteractionObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	InteractionObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_PhysicsBody));
}

void UCPInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	
	if (AActor* OwnerActor = GetOwner())
	{
		Camera = OwnerActor->FindComponentByClass<UCameraComponent>();
	}

	if (Camera)
	{
		// 카메라를 찾았다면 Trace 타이머 시작
		GetWorld()->GetTimerManager().SetTimer(
			TraceTimerHandle,
			this,
			&UCPInteractionComponent::PerformTrace,
			TraceUpdateInterval,
			true
		);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[Interaction] 카메라 컴포넌트를 찾을 수 없습니다."));
	}
	
	BindRetryCount = 0;
	GetWorld()->GetTimerManager().SetTimer(
		IMCBindingTimerHandle,
		this,
		&UCPInteractionComponent::TryBindInputMappingContext,
		0.1f,
		true
	);
}

void UCPInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SessionPhase == ECPInteractionPhase::Resolving)
	{
		StopResolvingHarvestMontage();
		CompleteCustomSession(false);
	}
	
	else if (IsCustomSessionActive())
	{
		FCPInteractionResult Result;
		Result.Outcome = ECPInteractionOutcome::Cancelled;
		Result.Reason = ECPInteractionEndReason::Interrupted;
		FinishCustomSession(Result, false);
	}
	
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(TraceTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(InteractionAlignmentTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(InteractionTimerHandle);
		GetWorld()->GetTimerManager().ClearTimer(IMCBindingTimerHandle);
	}
	
	InteractionBlockers.Reset();
	Super::EndPlay(EndPlayReason);
}

bool UCPInteractionComponent::IsTimedInteractionAligning() const
{
	return InteractingTarget.IsValid() && (bTimedInteractionAligning || SessionPhase == ECPInteractionPhase::Preparing);
}

FRotator UCPInteractionComponent::GetTimedInteractionFacingRotation() const
{
	return MakeInteractionFacingRotation(InteractingTarget.Get());
}

float UCPInteractionComponent::GetInteractionFacingRotationSpeed() const
{
	return InteractionFacingRotationSpeed;
}

void UCPInteractionComponent::PerformTrace()
{
	if (IsCustomSessionActive()) return;
	if (IsInteractionBlocked()) return;
	if (!IsValid(Camera) || !IsValid(GetOwner()))
    {
		UpdateCurrentTarget(nullptr);
        return;
    }

    UWorld* World = GetWorld();

    if (!IsValid(World) || TraceDistance <= 0.f || InteractionSweepRadius <= 0.f)
    {
    	UpdateCurrentTarget(nullptr);
        return;
    }

    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(GetOwner());

    const FVector CameraStart = Camera->GetComponentLocation();
    const FVector CameraForward = Camera->GetForwardVector().GetSafeNormal();
    const FVector CameraEnd = CameraStart + CameraForward * CameraTraceDistance;

    FHitResult CameraHit;

    const bool bCameraHit = World->LineTraceSingleByChannel(
        CameraHit,
        CameraStart,
        CameraEnd,
        ECC_Visibility,
        QueryParams
    );

    const FVector AimPoint = bCameraHit ? CameraHit.ImpactPoint : CameraEnd;

    const FVector CharacterLocation = GetOwner()->GetActorLocation();
    const FVector SphereStart = CharacterLocation + FVector::UpVector * TraceHeightOffset;
    const FVector DirectionToAim = (AimPoint - SphereStart).GetSafeNormal();

    if (DirectionToAim.IsNearlyZero())
    {
    	UpdateCurrentTarget(nullptr);
        return;
    }

    const FVector SphereEnd = SphereStart + DirectionToAim * TraceDistance;

    FCollisionObjectQueryParams ObjectQueryParams;

    for (const TEnumAsByte<EObjectTypeQuery>& ObjectType : InteractionObjectTypes)
    {
        const ECollisionChannel CollisionChannel = UEngineTypes::ConvertToCollisionChannel(ObjectType.GetValue());

        if (CollisionChannel != ECC_MAX)
        {
            ObjectQueryParams.AddObjectTypesToQuery(CollisionChannel);
        }
    }

    TArray<FHitResult> InteractionHits;

    const bool bHasInteractionHits = World->SweepMultiByObjectType(
        InteractionHits,
        SphereStart,
        SphereEnd,
        FQuat::Identity,
        ObjectQueryParams,
        FCollisionShape::MakeSphere(InteractionSweepRadius),
        QueryParams
    );

	AActor* BestTarget = bHasInteractionHits 
		? SelectBestInteractionTarget(InteractionHits, CameraStart, CameraForward) : nullptr;

#if ENABLE_DRAW_DEBUG
    if (CVarDebugInteraction.GetValueOnGameThread())
    {
        DrawDebugLine(
            World,
            CameraStart,
            AimPoint,
            bCameraHit ? FColor::Blue : FColor::Cyan,
            false,
            TraceUpdateInterval,
            0,
            1.5f
        );

        DrawDebugLine(
            World,
            SphereStart,
            SphereEnd,
            IsValid(BestTarget) ? FColor::Green : FColor::Red,
            false,
            TraceUpdateInterval,
            0,
            1.5f
        );

        DrawDebugSphere(
            World,
            SphereEnd,
            InteractionSweepRadius,
            12,
            IsValid(BestTarget) ? FColor::Green : FColor::Red,
            false,
            TraceUpdateInterval
        );

        TSet<AActor*> DebuggedActors;

        for (const FHitResult& InteractionHit : InteractionHits)
        {
            AActor* HitActor = InteractionHit.GetActor();

            if (!IsValid(HitActor) || DebuggedActors.Contains(HitActor))
            {
                continue;
            }

            DebuggedActors.Add(HitActor);

            if (!HitActor->FindComponentByClass<UCPInteractableComponent>())
            {
                continue;
            }

            const FVector FocusLocation = GetInteractionFocusLocation(HitActor);
            const FColor CandidateColor = HitActor == BestTarget ? FColor::Green : FColor::Yellow;

            DrawDebugSphere(
                World,
                FocusLocation,
                HitActor == BestTarget ? 14.f : 8.f,
                12,
                CandidateColor,
                false,
                TraceUpdateInterval
            );
        }

        if (IsValid(BestTarget))
        {
            DrawDebugString(
                World,
                GetInteractionFocusLocation(BestTarget) + FVector::UpVector * 30.f,
                BestTarget->GetName(),
                nullptr,
                FColor::Green,
                TraceUpdateInterval
            );
        }
    }
#endif

	UpdateCurrentTarget(BestTarget);
}

bool UCPInteractionComponent::IsInteractionBlocked() const
{
	return InteractionBlockers.ContainsByPredicate([](const TWeakObjectPtr<UObject>& Source) { return Source.IsValid(); });
}

void UCPInteractionComponent::RemoveInteractionBlock(UObject* Source)
{
	InteractionBlockers.RemoveAllSwap([Source](const TWeakObjectPtr<UObject>& Entry) { return !Entry.IsValid() || Entry.Get() == Source; });
}

void UCPInteractionComponent::AddInteractionBlock(UObject* Source)
{
	if (!IsValid(Source)) return;
	InteractionBlockers.RemoveAllSwap([](const TWeakObjectPtr<UObject>& Entry) { return !Entry.IsValid(); });

	const bool bAlreadyBlocked = !InteractionBlockers.IsEmpty();
	InteractionBlockers.AddUnique(Source);
	if (bAlreadyBlocked) return;
	
	if (UCPToolHarvestComponent* Tool = GetOwner()->FindComponentByClass<UCPToolHarvestComponent>())
		Tool->CancelToolInteraction();
	
	if (IsCustomSessionActive())
		CancelCustomSession(ECPInteractionEndReason::Interrupted);
	
	else if (InteractingTarget.IsValid()) CancelTimedInteraction();
	
	UpdateCurrentTarget(nullptr);
}

void UCPInteractionComponent::TryInteract()
{
    if (const UCPToolHarvestComponent* Tool = GetOwner()->FindComponentByClass<UCPToolHarvestComponent>())
        if (Tool->IsSwinging()) return;

	// 시간형 상호작용 실행중엔 상호작용 Try 하지 않음
	if (IsInteractionBlocked() || IsCustomSessionActive()
		|| InteractingTarget.IsValid() || !CurrentTarget.IsValid()) return;

	AActor* Target = CurrentTarget.Get();
	AActor* Interactor = GetOwner();
	
	UCPInteractableComponent* InteractableComp = Target->FindComponentByClass<UCPInteractableComponent>();
	if (!InteractableComp || !InteractableComp->CanInteract(Interactor)) return;
	
	// 채집 세션이 있는지 판단. 있다면 해당 세션 상호작용으로
	if (InteractableComp->UseInteractionSession())
	{
		APawn* Pawn = Cast<APawn>(GetOwner());
		
		ACPPlayerController* PC = Pawn ? Cast<ACPPlayerController>(Pawn->GetController()) : nullptr;
		TSharedPtr<FCPInteractionInputProcessor> Input = PC ? PC->GetInteractionInputProcessor() : nullptr;
		UEnhancedInputLocalPlayerSubsystem* Subsystem = PC && PC->GetLocalPlayer()
			? PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
		FKey Key;
		
		if (Input.IsValid() && Subsystem && InteractAction
			&& Input->PickInteractionKey(Subsystem->QueryKeysMappedToAction(InteractAction), Key))
			TryStartCustomSessionFromKey(Key);
		
		return;
	}
	
	// 시간형 상호작용인지 검사
	const float Duration = InteractableComp->GetInteractionDuration();
	if (Duration > 0.f)
	{
		StartTimedInteraction(Target, Duration);
		return;
	}
	
	// 시간형 상호작용이 아니면 즉시 실행
	InteractableComp->TryInteract(Interactor);
	UpdateCurrentTarget(CurrentTarget.Get());
}

void UCPInteractionComponent::StartTimedInteraction(AActor* Target, float Duration)
{
	UE_LOG(LogTemp, Warning, TEXT("[InteractionComp] 시간형 상호작용 시작"));
	
	if (!IsValid(Target) || Duration <= 0.f || InteractingTarget.IsValid())
	{
		return;
	}

	UWorld* World = GetWorld();
	AActor* Interactor = GetOwner();

	if (!IsValid(World) || !IsValid(Interactor))
	{
		return;
	}

	InteractingTarget = Target;
	InteractionDuration = Duration;
	InteractionElapsedTime = 0.f;
	InteractionStartLocation = Interactor->GetActorLocation();

	bTimedInteractionAligning = true;
	InteractionAlignmentElapsedTime = 0.f;

	// AnimBP를 Release 상태로 변경
	OnInteractionAlignmentStarted.Broadcast();
	OnInteractionProgressChanged.Broadcast(0.f);
	UpdateCurrentTarget(CurrentTarget.Get());

	// 이 타이머는 회전하지 않고 유효성만 검사
	World->GetTimerManager().SetTimer(
		InteractionAlignmentTimerHandle,
		this,
		&UCPInteractionComponent::ValidateTimedInteractionAlignment,
		InteractionAlignmentValidationInterval,
		true
	);
}

void UCPInteractionComponent::UpdateTimedInteraction()
{
	if (!InteractingTarget.IsValid())
	{
		CancelTimedInteraction();
		return;
	}

	if (HasInteractorMoved())
	{
		CancelTimedInteraction();
		return;
	}

	InteractionElapsedTime += InteractionUpdateInterval;

	const float Progress = InteractionDuration > 0.f ? FMath::Clamp(InteractionElapsedTime / InteractionDuration, 0.f, 1.f) : 0.f;

	OnInteractionProgressChanged.Broadcast(Progress);

	if (InteractionElapsedTime >= InteractionDuration)
	{
		CompleteTimedInteraction();
	}
}

void UCPInteractionComponent::CompleteTimedInteraction()
{
	if (IsCustomSessionActive()) return;
	
	UWorld* World = GetWorld();
	if (!World) return;

	World->GetTimerManager().ClearTimer(InteractionAlignmentTimerHandle);
	World->GetTimerManager().ClearTimer(InteractionTimerHandle);

	AActor* Target = InteractingTarget.Get();
	AActor* Interactor = GetOwner();

	// 진행상태 초기화
	InteractingTarget.Reset();

	InteractionDuration = 0.f;
	InteractionElapsedTime = 0.f;
	InteractionStartLocation = FVector::ZeroVector;

	bTimedInteractionAligning = false;
	InteractionAlignmentElapsedTime = 0.f;

	if (!IsValid(Target)){
		OnInteractionProgressChanged.Broadcast(0.f);
		OnInteractionCancelled.Broadcast();
		UpdateCurrentTarget(CurrentTarget.Get());
		return;
	}
	
	UCPInteractableComponent* InteractableComp = Target->FindComponentByClass<UCPInteractableComponent>();
	if (!IsValid(InteractableComp)){
		OnInteractionProgressChanged.Broadcast(0.f);
		OnInteractionCancelled.Broadcast();
		UpdateCurrentTarget(CurrentTarget.Get());
		return;
	}

	// 시간이 끝나면 상호작용 호출
	InteractableComp->TryInteract(Interactor);
	OnInteractionCompleted.Broadcast();
	InteractableComp->RefreshUI();
}

void UCPInteractionComponent::BeginTimedInteraction()
{
	if (IsCustomSessionActive()) return;
	
	if (!bTimedInteractionAligning)
	{
		return;
	}

	UWorld* World = GetWorld();
	AActor* Target = InteractingTarget.Get();
	AActor* Interactor = GetOwner();

	UCPInteractableComponent* InteractableComp = Target->FindComponentByClass<UCPInteractableComponent>();
	if (!IsValid(World) ||
		!IsValid(Target) ||
		!IsValid(Interactor) ||
		!IsValid(InteractableComp))
	{
		CancelTimedInteraction();
		return;
	}

	World->GetTimerManager().ClearTimer(InteractionAlignmentTimerHandle);

	bTimedInteractionAligning = false;
	InteractionAlignmentElapsedTime = 0.f;

	OnInteractionStarted.Broadcast();
	OnInteractionProgressChanged.Broadcast(0.f);

	// 여기에서 처음으로 조사/채집 몽타주 실행
	InteractableComp->BeginTimeInteraction(Interactor);
	UpdateCurrentTarget(CurrentTarget.Get());
	World->GetTimerManager().SetTimer(
		InteractionTimerHandle,
		this,
		&UCPInteractionComponent::UpdateTimedInteraction,
		InteractionUpdateInterval,
		true
	);
}

void UCPInteractionComponent::SetActorHighlight(AActor* Target, bool bHighlighted)
{
	if (!Target) return;
	
	// 하이라이트 인터페이스를 구현한 액터면 그 구현을 우선 사용
	if (Target->Implements<UCPHighlightable>())
	{
		ICPHighlightable::Execute_SetHighlight(Target, bHighlighted);
		return;
	}
	
	UMaterialInterface* Overlay = bHighlighted ? HighlightMaterial : nullptr;
	
	static const FName NoHighlightTag(TEXT("NoHighlight"));
	
	TArray<UMeshComponent*> Meshes;
	Target->GetComponents<UMeshComponent>(Meshes);
	
	for (UMeshComponent* Mesh : Meshes)
	{
		if (!Mesh 
			|| Mesh->IsA<UWidgetComponent>()
			|| Mesh->ComponentHasTag(NoHighlightTag)
			)
		{
			continue;
		}
		
		// Stencil 값
		static constexpr int32 HighlightStencilValue = 1;
		
		Mesh->SetRenderCustomDepth(bHighlighted);
		Mesh->SetCustomDepthStencilValue(bHighlighted ? HighlightStencilValue : 0);
	}	
	
}

UMeshComponent* UCPInteractionComponent::FindTopMesh(AActor* Target)
{
	if (!Target) return nullptr;
	
	// 루트가 메쉬면 바로 사용
	if (UMeshComponent* RootMesh = Cast<UMeshComponent>(Target->GetRootComponent()))
	{
		if (!RootMesh->IsA<UWidgetComponent>())
		{
			return RootMesh;
		}
	}
	
	TArray<UMeshComponent*> MeshComponents;
	Target->GetComponents<UMeshComponent>(MeshComponents);
	
	UMeshComponent* BestMesh = nullptr;
	int32 BestDepth = MAX_int32;
	
	for (UMeshComponent* Comp : MeshComponents)
	{
		if (!Comp || !Comp->IsA<UWidgetComponent>()) continue;
		
		int32 Depth = 0;
		for (USceneComponent* Parent = Comp->GetAttachParent(); Parent; Parent = Parent->GetAttachParent())
		{
			++Depth;	
		}
		
		if (Depth < BestDepth)
		{
			BestDepth = Depth;
			BestMesh = Comp;
		}
	}
	return BestMesh;
}

AActor* UCPInteractionComponent::SelectBestInteractionTarget(const TArray<FHitResult>& InteractionHits, const FVector& CameraLocation, const FVector& CameraForward) const
{
    AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor)) return nullptr;

	AActor* BestEnabledTarget = nullptr;
	AActor* BestDisabledTarget = nullptr;
	
	float BestEnabledScore = -BIG_NUMBER;
	float BestDisabledScore = -BIG_NUMBER;

    TSet<AActor*> ProcessedActors;

    for (const FHitResult& InteractionHit : InteractionHits){
	    AActor* Candidate = InteractionHit.GetActor();
    	if (!IsValid(Candidate) || Candidate == OwnerActor || ProcessedActors.Contains(Candidate)) continue;

    	ProcessedActors.Add(Candidate);
    	
    	UCPInteractableComponent* InteractableComponent = Candidate->FindComponentByClass<UCPInteractableComponent>();
    	if (!IsValid(InteractableComponent)) continue;

    	const FVector TargetLocation = GetInteractionFocusLocation(Candidate);
    	const FVector DirectionToTarget = (TargetLocation - CameraLocation).GetSafeNormal();

    	if (DirectionToTarget.IsNearlyZero()) continue;

    	const float CameraAlignment = FVector::DotProduct(CameraForward, DirectionToTarget);

    	if (CameraAlignment < MinimumCameraAlignment) continue;
    	if (!HasLineOfSightToTarget(Candidate, CameraLocation, TargetLocation)) continue;

    	float CandidateScore = CalculateInteractionScore(InteractionHit, TargetLocation, CameraLocation, CameraForward);

    	if (CurrentTarget.Get() == Candidate){
    		CandidateScore += CurrentTargetScoreBonus;
    	}

    	if (InteractableComponent->CanInteract(GetOwner())){
    		if (CandidateScore > BestEnabledScore){
    			BestEnabledScore = CandidateScore;
    			BestEnabledTarget = Candidate;
    		}
    		continue;
    	}
    	
    	if (CandidateScore > BestDisabledScore){
    		BestDisabledScore = CandidateScore;
    		BestDisabledTarget = Candidate;
    	}
    }
	
    return IsValid(BestEnabledTarget) ? BestEnabledTarget : BestDisabledTarget;
}

FVector UCPInteractionComponent::GetInteractionFocusLocation(const AActor* Target) const
{
	if (!IsValid(Target))
	{
		return FVector::ZeroVector;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	Target->GetActorBounds(true, BoundsOrigin, BoundsExtent);

	if (!BoundsExtent.IsNearlyZero())
	{
		return BoundsOrigin;
	}

	return Target->GetActorLocation();
}

bool UCPInteractionComponent::HasLineOfSightToTarget(const AActor* Target, const FVector& CameraLocation, const FVector& TargetLocation) const
{
	if (!IsValid(Target))
	{
		return false;
	}

	UWorld* World = GetWorld();

	if (!IsValid(World))
	{
		return false;
	}

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());

	FHitResult VisibilityHit;

	const bool bHitSomething = World->LineTraceSingleByChannel(
		VisibilityHit,
		CameraLocation,
		TargetLocation,
		ECC_Visibility,
		QueryParams
	);

	if (!bHitSomething)
	{
		return true;
	}

	return VisibilityHit.GetActor() == Target;
}

float UCPInteractionComponent::CalculateInteractionScore(const FHitResult& HitResult, const FVector& TargetLocation, const FVector& CameraLocation, const FVector& CameraForward) const
{
	const FVector DirectionToTarget = (TargetLocation - CameraLocation).GetSafeNormal();
	const float RawAlignment = FVector::DotProduct(CameraForward, DirectionToTarget);

	const float AlignmentScore = FMath::GetMappedRangeValueClamped(
		FVector2D(MinimumCameraAlignment, 1.f),
		FVector2D(0.f, 1.f),
		RawAlignment
	);

	const float SafeTraceDistance = FMath::Max(TraceDistance, 1.f);
	const float DistanceRatio = FMath::Clamp(HitResult.Distance / SafeTraceDistance, 0.f, 1.f);
	const float DistanceScore = 1.f - DistanceRatio;

	return AlignmentScore * AlignmentScoreWeight + DistanceScore * DistanceScoreWeight;
}

void UCPInteractionComponent::UpdateCurrentTarget(AActor* NewTarget)
{
	if (!IsValid(NewTarget)){
		NewTarget = nullptr;
	}
	
	if (CurrentTarget.Get() == NewTarget){
		if (!IsValid(NewTarget)) return;
		
		UCPInteractableComponent* CurrentComp = NewTarget->FindComponentByClass<UCPInteractableComponent>();
		if (!IsValid(CurrentComp)) return;
		
		CurrentComp->RefreshUI();
		return;
	}
	
	if (AActor* PreviousTarget = CurrentTarget.Get())
	{
		SetActorHighlight(PreviousTarget, false);
		if (UCPInteractableComponent* PrevComp = PreviousTarget->FindComponentByClass<UCPInteractableComponent>()){
			PrevComp->EndFocus(GetOwner());
		}
	}

	CurrentTarget = NewTarget;
	if (!IsValid(NewTarget)) return;
	
	UCPInteractableComponent* NewComp = NewTarget->FindComponentByClass<UCPInteractableComponent>();
	if (!IsValid(NewComp)) return;
	
	SetActorHighlight(NewTarget, true);
	NewComp->BeginFocus(GetOwner());
}

bool UCPInteractionComponent::HasInteractorMoved() const
{
	const AActor* Interactor = GetOwner();

	if (!IsValid(Interactor))
	{
		return true;
	}

	const float MovedDistanceSquared = FVector::DistSquared(InteractionStartLocation, Interactor->GetActorLocation());

	return MovedDistanceSquared > FMath::Square(InteractionCancelDistance);
}

void UCPInteractionComponent::CancelTimedInteraction()
{
	if (IsCustomSessionActive())
	{
		CancelCustomSession(ECPInteractionEndReason::Interrupted);
		
		return;
	}
	
	UWorld* World = GetWorld();

	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(InteractionAlignmentTimerHandle);
		World->GetTimerManager().ClearTimer(InteractionTimerHandle);
	}

	const bool bHadTimedInteraction = InteractingTarget.IsValid() || bTimedInteractionAligning || InteractionDuration > 0.f;

	InteractingTarget.Reset();

	InteractionDuration = 0.f;
	InteractionElapsedTime = 0.f;
	InteractionStartLocation = FVector::ZeroVector;

	bTimedInteractionAligning = false;
	InteractionAlignmentElapsedTime = 0.f;

	if (!bHadTimedInteraction)
	{
		return;
	}

	OnInteractionProgressChanged.Broadcast(0.f);
	OnInteractionCancelled.Broadcast();
	UpdateCurrentTarget(CurrentTarget.Get());
}

FRotator UCPInteractionComponent::MakeInteractionFacingRotation(const AActor* Target) const
{
	const AActor* Interactor = GetOwner();

	if (!IsValid(Interactor))
	{
		return FRotator::ZeroRotator;
	}

	if (!IsValid(Target))
	{
		return FRotator(0.f, Interactor->GetActorRotation().Yaw, 0.f);
	}

	const FVector TargetLocation = GetInteractionFocusLocation(Target);
	FVector DirectionToTarget = TargetLocation - Interactor->GetActorLocation();

	DirectionToTarget.Z = 0.f;

	if (DirectionToTarget.IsNearlyZero())
	{
		return FRotator(0.f, Interactor->GetActorRotation().Yaw, 0.f);
	}

	return FRotator(0.f, DirectionToTarget.Rotation().Yaw, 0.f);
}

void UCPInteractionComponent::ValidateTimedInteractionAlignment()
{
	if (!bTimedInteractionAligning)
	{
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().ClearTimer(InteractionAlignmentTimerHandle);
		}

		return;
	}

	if (!IsValid(GetOwner()) || !InteractingTarget.IsValid())
	{
		CancelTimedInteraction();
		return;
	}

	if (HasInteractorMoved())
	{
		CancelTimedInteraction();
		return;
	}

	InteractionAlignmentElapsedTime += InteractionAlignmentValidationInterval;
	
	if (InteractionAlignmentElapsedTime >= InteractionFacingReleaseDuration)
	{
		if (FinishTimedInteractionAlignment())
		{
			return;
		}
	}

	if (InteractionAlignmentElapsedTime >= InteractionAlignmentTimeout)
	{
		CancelTimedInteraction();
	}
}

bool UCPInteractionComponent::FinishTimedInteractionAlignment()
{
	if (IsCustomSessionActive()) return false;
	
	if (!bTimedInteractionAligning)
	{
		return false;
	}

	AActor* Interactor = GetOwner();
	AActor* Target = InteractingTarget.Get();

	if (!IsValid(Interactor) || !IsValid(Target))
	{
		CancelTimedInteraction();
		return false;
	}

	if (HasInteractorMoved())
	{
		CancelTimedInteraction();
		return false;
	}

	const FRotator TargetRotation = MakeInteractionFacingRotation(Target);
	const float CurrentYaw = Interactor->GetActorRotation().Yaw;

	const float RemainingYaw = FMath::Abs(
		FMath::FindDeltaAngleDegrees(
			CurrentYaw,
			TargetRotation.Yaw
		)
	);

	if (RemainingYaw > InteractionFacingTolerance)
	{
		return false;
	}

	// 마지막 미세 오차 정리
	Interactor->SetActorRotation(TargetRotation);

	BeginTimedInteraction();
	return true;
}

bool UCPInteractionComponent::CanReachToolTarget(const AActor* Target, float ToolReach) const
{
	if (!IsValid(GetOwner()) || !IsValid(Target) || Target->IsHidden()
	|| !Target->GetActorEnableCollision() || !FMath::IsFinite(ToolReach) || ToolReach <= 0.f
	|| !FMath::IsFinite(TraceDistance) || TraceDistance <= 0.f
	|| !FMath::IsFinite(TraceHeightOffset)) return false;

	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC) return false;

	const FVector Start = GetOwner()->GetActorLocation() + FVector(0.f, 0.f, TraceHeightOffset);
	const FVector TargetLocation = GetToolReachPoint(Target, Start);
	const float Reach = FMath::Min(ToolReach, TraceDistance);
	if (TargetLocation.ContainsNaN() || Start.ContainsNaN()
		|| FVector::DistSquared(Start, TargetLocation) > FMath::Square(Reach)) return false;

	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	
	return HasLineOfSightToTarget(Target, ViewLocation, TargetLocation)
		&& HasLineOfSightToTarget(Target, Start, TargetLocation);
}

#pragma region IMC
void UCPInteractionComponent::TryBindInputMappingContext()
{
	UWorld* World = GetWorld();
	if (!World) return;
	if (!InteractionMappingContext || !InteractAction)
	{
		// IMC, IA가 할당 안 되어 있으면 시도할 필요조차 없으니 타이머 즉시 종료
		World->GetTimerManager().ClearTimer(IMCBindingTimerHandle);
		return;
	}

	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	UEnhancedInputComponent* Input = Pawn ? Cast<UEnhancedInputComponent>(Pawn->InputComponent) : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC && PC->GetLocalPlayer()
		? PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	
	if (PC && PC->IsLocalPlayerController() && Input && Subsystem)
	{
		// 플레이어 인터렉션용 IMC를 추가, priority = 1, 값이 높을 수록 우선
		Subsystem->AddMappingContext(InteractionMappingContext, 1);
		// Started(누른 순간)에 TryInteract 함수 실행
		Input->BindAction(InteractAction, ETriggerEvent::Started, this, &UCPInteractionComponent::TryInteract);
		Input->BindAction(InteractAction, ETriggerEvent::Completed, this, &UCPInteractionComponent::HandleInteractionReleased);
		Input->BindAction(InteractAction, ETriggerEvent::Canceled, this, &UCPInteractionComponent::HandleInteractionReleased);
		World->GetTimerManager().ClearTimer(IMCBindingTimerHandle);
		
		return;
	}
	
	// 50회(약 5초)가 지나도 안 되면 포기
	if (++BindRetryCount >= 50)
	{
		World->GetTimerManager().ClearTimer(IMCBindingTimerHandle);
		UE_LOG(LogTemp, Error, TEXT("Could not bind interaction input for %s"), *GetNameSafe(GetOwner()));
	}
}
#pragma endregion

bool UCPInteractionComponent::TryStartCustomSessionFromKey(FKey Key)
{
    if (IsInteractionBlocked() || IsCustomSessionActive() || InteractingTarget.IsValid()
        || !Key.IsValid() || Key.IsAnalog() || Key.IsGamepadKey() || Key == EKeys::Escape) return false;
	
    APawn* Pawn = Cast<APawn>(GetOwner());
    ACPPlayerController* PC = Pawn ? Cast<ACPPlayerController>(Pawn->GetController()) : nullptr;
    UWorld* World = GetWorld();
    UEnhancedInputLocalPlayerSubsystem* Subsystem = PC && PC->GetLocalPlayer()
        ? PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	
    if (!Subsystem || !InteractAction
        || !Subsystem->QueryKeysMappedToAction(InteractAction).Contains(Key)) return false;
    if (const UCPToolHarvestComponent* Tool = GetOwner()->FindComponentByClass<UCPToolHarvestComponent>())
        if (Tool->IsSwinging()) return true;


    // 종료 직후 trace 주기를 기다리지 않고 새 입력의 현재 대상을 선택한다.
    PerformTrace();
    AActor* Target = CurrentTarget.Get();
    UCPInteractableComponent* Comp = Target
        ? Target->FindComponentByClass<UCPInteractableComponent>() : nullptr;
	
    if (!Comp || !Comp->UseInteractionSession()) return false;

    // 여기부터 이 입력은 커스텀 채집 시작용이다. 실패해도 기존 액션으로 흘리지 않는다.
    UCPHarvestComponent* Harvest = Cast<UCPHarvestComponent>(Comp);
    TSharedPtr<FCPInteractionInputProcessor> Input = PC->GetInteractionInputProcessor();
    const UCPHarvestProfile* Profile = Harvest ? Harvest->GetHarvestProfile() : nullptr;
	
    if (!World || World->IsPaused() || !Harvest || !Harvest->CanInteract(Pawn) || !Profile
        || !Input.IsValid() || !Input->IsViewportFocused()) return true;
	
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	TSubclassOf<UCPHarvestMinigameWidget> WidgetClass;
	if (UISettings) WidgetClass = UISettings->HarvestMinigameWidgetClass.LoadSynchronous();
	if (!WidgetClass || WidgetClass->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogTemp, Error, TEXT("Set HarvestMinigameWidgetClass to a concrete WBP in UI Settings."));
		return true;
	}
	
    if (const UCPHealthComponent* Health = Pawn->FindComponentByClass<UCPHealthComponent>())
        if (Health->IsDead()) return true;

    ActiveSession = Harvest->CreateInteractionSession(this, Pawn);
	
    if (!ActiveSession) return true;
	
    if (!Input->BeginCapture(this, Key))
    {
        ActiveSession = nullptr;
        return true;
    }
	
    SessionPhase = ECPInteractionPhase::Preparing;
    SessionController = PC;
    SessionHarvest = Harvest;
    SessionInteractionKey = Key;
    SessionResourceRevision = Harvest->GetResourceRevision();
    SessionPreparationDuration = Profile->PreparationDuration;
    SessionPreparationStartedAt = World->GetTimeSeconds();
    LastSessionUpdateAt = SessionPreparationStartedAt;
    InteractingTarget = Target;
    InteractionStartLocation = GetOwner()->GetActorLocation();
    bTimedInteractionAligning = false;
    World->GetTimerManager().ClearTimer(InteractionTimerHandle);
    World->GetTimerManager().ClearTimer(InteractionAlignmentTimerHandle);
    PC->SetIgnoreMoveInput(true);
    bSessionOwnsMoveLock = true;
    bSavedControllerYaw = Pawn->bUseControllerRotationYaw;
    Pawn->bUseControllerRotationYaw = false;
    bSessionOwnsRotationSettings = true;
    Pawn->ConsumeMovementInputVector();
	
    if (ACharacter* Character = Cast<ACharacter>(Pawn))
    {
        UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
        bSavedOrientToMovement = Movement->bOrientRotationToMovement;
        bSavedControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
        Movement->bOrientRotationToMovement = false;
        Movement->bUseControllerDesiredRotation = false;
        Movement->StopMovementImmediately();
    }
	
    PC->FlushPressedKeys();
    if (SessionPhase != ECPInteractionPhase::Preparing) return true;
	
	HarvestWidget = CreateWidget<UCPHarvestMinigameWidget>(PC, WidgetClass);
	
    if (!HarvestWidget)
    {
        CancelCustomSession(ECPInteractionEndReason::Interrupted);
        return true;
    }
	
    HarvestWidget->AddToViewport(500);
    SetComponentTickEnabled(true);
    UpdateCustomWidget();
    OnInteractionAlignmentStarted.Broadcast();
	
    return true;
}

bool UCPInteractionComponent::IsCustomTargetValid() const
{
    const APawn* Pawn = Cast<APawn>(GetOwner());
    const ACPPlayerController* PC = SessionController.Get();
    const UCPHarvestComponent* Harvest = SessionHarvest.Get();
	
    if (!IsValid(Pawn) || !PC || PC->GetPawn() != Pawn || IsInteractionBlocked()
        || !InteractingTarget.IsValid() || !Harvest
        || Harvest->GetOwner() != InteractingTarget.Get()
        || Harvest->GetResourceRevision() != SessionResourceRevision
        || !Harvest->CanInteract(GetOwner())) return false;
	
    if (const UCPHealthComponent* Health = Pawn->FindComponentByClass<UCPHealthComponent>())
        if (Health->IsDead()) return false;
	
    return true;
}

void UCPInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
    FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
    if (!IsCustomSessionActive()) return;
	
	if (SessionPhase == ECPInteractionPhase::Resolving)
	{
		UpdateResolvingHarvestMontage();
		
		return;
	}
	
    ACPPlayerController* PC = SessionController.Get();
    TSharedPtr<FCPInteractionInputProcessor> Input = PC ? PC->GetInteractionInputProcessor() : nullptr;
    UWorld* World = GetWorld();
	
    if (!IsCustomTargetValid() || !World || !Input.IsValid()
        || !Input->IsViewportFocused() || World->IsPaused())
    {
        CancelCustomSession(ECPInteractionEndReason::TargetLost);
        return;
    }
	
    if (SessionPhase == ECPInteractionPhase::Preparing)
    {
        const float Elapsed = static_cast<float>(World->GetTimeSeconds() - SessionPreparationStartedAt);
        const FRotator Desired = MakeInteractionFacingRotation(InteractingTarget.Get());
    	
        if (Elapsed >= InteractionFacingReleaseDuration)
            GetOwner()->SetActorRotation(FMath::RInterpConstantTo(GetOwner()->GetActorRotation(),
                Desired, DeltaTime, InteractionFacingRotationSpeed));
    	
        const float ActualYaw = GetOwner()->GetActorRotation().Yaw;
        const float RemainingYaw = FMath::Abs(FMath::FindDeltaAngleDegrees(ActualYaw, Desired.Yaw));
        const bool bAligned = Elapsed >= InteractionFacingReleaseDuration
            && RemainingYaw <= InteractionFacingTolerance;
    	
        if (!bAligned && Elapsed >= InteractionAlignmentTimeout)
        {
            UE_LOG(LogTemp, Warning,
                TEXT("Harvest alignment timeout: target=%s actualYaw=%.2f desiredYaw=%.2f gap=%.2f speed=%.2f tolerance=%.2f release=%.2f timeout=%.2f elapsed=%.2f"),
                *GetNameSafe(InteractingTarget.Get()), ActualYaw, Desired.Yaw, RemainingYaw,
                InteractionFacingRotationSpeed, InteractionFacingTolerance,
                InteractionFacingReleaseDuration, InteractionAlignmentTimeout, Elapsed);
            CancelCustomSession(ECPInteractionEndReason::Interrupted);
            return;
        }
    	
        if (bAligned && Elapsed >= SessionPreparationDuration
            && !Input->HasOtherHeldKeys(SessionInteractionKey))
        {
            GetOwner()->SetActorRotation(Desired);
            InteractionStartLocation = GetOwner()->GetActorLocation();
            LastSessionUpdateAt = World->GetTimeSeconds();
            SessionPhase = ECPInteractionPhase::Running;
            ActiveSession->Begin(Input->IsHeld(SessionInteractionKey));
            UE_LOG(LogTemp, Log, TEXT("Harvest running: target=%s method=%d"),
                *GetNameSafe(InteractingTarget.Get()), static_cast<int32>(ActiveSession->GetView().Method));
            OnInteractionStarted.Broadcast();
            // 성공 전에는 줍기 몽타주를 시작하지 않는다.
        }
    }
	
    else if (SessionPhase == ECPInteractionPhase::Running)
    {
        if (HasInteractorMoved())
        {
            UE_LOG(LogTemp, Warning, TEXT("Harvest interrupted: interactor moved during Running."));
            CancelCustomSession(ECPInteractionEndReason::Interrupted);
        	
            return;
        }
    	
        UpdateCustomSessionToNow();
    }
	
    UpdateCustomWidget();
}

void UCPInteractionComponent::UpdateCustomSessionToNow()
{
    if (SessionPhase != ECPInteractionPhase::Running || !ActiveSession || !GetWorld()) return;
	
    const double Now = GetWorld()->GetTimeSeconds();
    const float Delta = static_cast<float>(FMath::Max(0.0, Now - LastSessionUpdateAt));
    LastSessionUpdateAt = Now;
    ActiveSession->Advance(Delta);
	
    if (ActiveSession->IsFinished())
    {
        const FCPInteractionResult Result = ActiveSession->GetResult();
        FinishCustomSession(Result);
    }
}

void UCPInteractionComponent::RouteCustomSessionInput(const FCPInteractionInput& Input)
{
    if (SessionPhase == ECPInteractionPhase::Preparing)
    {
        UpdateCustomWidget();
        return;
    }
	
    if (SessionPhase != ECPInteractionPhase::Running || !ActiveSession) return;
	
    if (!IsCustomTargetValid() || !GetWorld() || GetWorld()->IsPaused() || HasInteractorMoved())
    {
        CancelCustomSession(ECPInteractionEndReason::TargetLost);
        return;
    }
	
    UpdateCustomSessionToNow();
	
    if (SessionPhase != ECPInteractionPhase::Running || !ActiveSession) return;
	
    ActiveSession->HandleInput(Input);
	
    if (ActiveSession->IsFinished())
    {
        const FCPInteractionResult Result = ActiveSession->GetResult();
        FinishCustomSession(Result);
    }
	
    else UpdateCustomWidget();
}

bool UCPInteractionComponent::IsInteractionInputHeld() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const UEnhancedPlayerInput* Input = PC ? Cast<UEnhancedPlayerInput>(PC->PlayerInput) : nullptr;
	return Input && InteractAction && Input->GetActionValue(InteractAction).IsNonZero();
}

void UCPInteractionComponent::HandleInteractionReleased()
{
	if (UCPToolHarvestComponent* Tool = GetOwner()->FindComponentByClass<UCPToolHarvestComponent>())
		Tool->ReleaseToolInteraction();
}

FVector UCPInteractionComponent::GetToolReachPoint(const AActor* Target, const FVector& From) const
{
	FVector Best = GetInteractionFocusLocation(Target);
	if (!IsValid(Target)) return Best;

	float BestDistSq = BIG_NUMBER;
	bool bFound = false;

	TInlineComponentArray<UPrimitiveComponent*> Primitives(Target);
	for (const UPrimitiveComponent* Primitive : Primitives)
	{
		if (!IsValid(Primitive) || !Primitive->IsCollisionEnabled()) continue;

		FVector Point;
		// 음수: 물리 바디 없음, 0: From이 충돌 내부
		if (Primitive->GetClosestPointOnCollision(From, Point) < 0.f) continue;

		const float DistSq = FVector::DistSquared(From, Point);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Point;
			bFound = true;
		}
	}

	return bFound ? Best : GetInteractionFocusLocation(Target);
}

FCPHarvestSessionView UCPInteractionComponent::GetHarvestSessionView() const
{
    FCPHarvestSessionView View = ActiveSession ? ActiveSession->GetView() : FCPHarvestSessionView();
    View.Phase = SessionPhase;
	
    if (SessionPhase == ECPInteractionPhase::Preparing && GetWorld())
    {
        View.PreparationRemaining = FMath::Max(0.f, SessionPreparationDuration
            - static_cast<float>(GetWorld()->GetTimeSeconds() - SessionPreparationStartedAt));
        const ACPPlayerController* PC = SessionController.Get();
        TSharedPtr<FCPInteractionInputProcessor> Input = PC ? PC->GetInteractionInputProcessor() : nullptr;
        View.bWaitingForOtherKeys = Input.IsValid() && Input->HasOtherHeldKeys(SessionInteractionKey);
    }
	
    return View;
}

void UCPInteractionComponent::UpdateCustomWidget()
{
    if (HarvestWidget) HarvestWidget->UpdateView(GetHarvestSessionView());
}

void UCPInteractionComponent::CancelCustomSession(ECPInteractionEndReason Reason)
{
	if (SessionPhase == ECPInteractionPhase::Resolving)
	{
		if (bWaitingForHarvestMontage)
		{
			StopResolvingHarvestMontage();
			// 보상은 이미 확정되었으므로 결과를 실패로 바꾸거나 다시 지급하지 않는다.
			CompleteCustomSession(true);
		}
		
		return;
	}
	
	if (SessionPhase != ECPInteractionPhase::Preparing && SessionPhase != ECPInteractionPhase::Running) return;
	
	FCPInteractionResult Result;
	Result.Outcome = ECPInteractionOutcome::Cancelled;
	Result.Reason = Reason;
	FinishCustomSession(Result);
}

void UCPInteractionComponent::FinishCustomSession(FCPInteractionResult Result, bool bNotify)
{
     if (!IsCustomSessionActive() || SessionPhase == ECPInteractionPhase::Resolving) return;
	
    const bool bTargetValid = IsCustomTargetValid();
    SessionPhase = ECPInteractionPhase::Resolving;
    bWaitingForHarvestMontage = false;
    ResolvingResult = Result;
    ResolvingAnimInstance.Reset();
    ResolvingMontage.Reset();
    ResolvingMontageInstanceId = INDEX_NONE;
    UCPHarvestComponent* Harvest = SessionHarvest.Get();
    UAnimMontage* Montage = Harvest ? Harvest->GetHarvestMontage() : nullptr;
	
    if (Harvest) Harvest->StopHarvestPresentation(GetOwner());
	
    if (Result.Outcome == ECPInteractionOutcome::Success)
    {
        if (!bTargetValid || !Harvest || !Harvest->TryInteract(GetOwner()))
        {
            ResolvingResult.Outcome = ECPInteractionOutcome::Failure;
            ResolvingResult.Reason = ECPInteractionEndReason::CommitFailed;
        }
    }
	
    // 지급 중 레벨 이동 등의 콜백이 이미 정리했으면 다시 정리/통지하지 않는다.
    if (SessionPhase != ECPInteractionPhase::Resolving) return;
	
    if (HarvestWidget) HarvestWidget->RemoveFromParent();
	
    HarvestWidget = nullptr;
    UpdateCurrentTarget(nullptr);

    if (ResolvingResult.Outcome == ECPInteractionOutcome::Success && IsValid(Montage))
    {
        USkeletalMeshComponent* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
        UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
        FAnimMontageInstance* Instance = Anim ? Anim->GetActiveInstanceForMontage(Montage) : nullptr;
    	
        if (Instance && Instance->IsValid())
        {
            ResolvingAnimInstance = Anim;
            ResolvingMontage = Montage;
            ResolvingMontageInstanceId = Instance->GetInstanceID();
        	
            if (bNotify && !IsInteractionBlocked() && SessionController.IsValid()
                && SessionController->GetPawn() == GetOwner())
            {
                bWaitingForHarvestMontage = true;
                SetComponentTickEnabled(true);
            	
                return;
            }
        	
            StopResolvingHarvestMontage();
        }
    }
	
    // 몽타주 미설정/재생 실패 또는 실패 판정은 즉시 복원한다.
    CompleteCustomSession(bNotify);
}

void UCPInteractionComponent::CompleteCustomSession(bool bNotify)
{
	if (SessionPhase != ECPInteractionPhase::Resolving || bCompletingSession) return;
	
    TGuardValue<bool> CompletingGuard(bCompletingSession, true);
    bWaitingForHarvestMontage = false;
    SetComponentTickEnabled(false);
    const FCPInteractionResult Result = ResolvingResult;
    ACPPlayerController* PC = SessionController.Get();
	
    if (PC)
    {
        if (TSharedPtr<FCPInteractionInputProcessor> Input = PC->GetInteractionInputProcessor())
            Input->EndCapture();
    	
        if (bSessionOwnsMoveLock) PC->SetIgnoreMoveInput(false);
    }
	
    bSessionOwnsMoveLock = false;
    if (bSessionOwnsRotationSettings)
    {
        if (APawn* Pawn = Cast<APawn>(GetOwner()))
        {
            Pawn->bUseControllerRotationYaw = bSavedControllerYaw;
            if (ACharacter* Character = Cast<ACharacter>(Pawn))
            {
                UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
                Movement->bOrientRotationToMovement = bSavedOrientToMovement;
                Movement->bUseControllerDesiredRotation = bSavedControllerDesiredRotation;
            }
        }
    }
	
    bSessionOwnsRotationSettings = false;
	
    if (HarvestWidget) HarvestWidget->RemoveFromParent();
	
    HarvestWidget = nullptr;
    ActiveSession = nullptr;
    ResolvingAnimInstance.Reset();
    ResolvingMontage.Reset();
    ResolvingMontageInstanceId = INDEX_NONE;
    SessionHarvest.Reset();
    SessionController.Reset();
    SessionInteractionKey = FKey();
    InteractingTarget.Reset();
    bTimedInteractionAligning = false;
    InteractionDuration = 0.f;
    InteractionElapsedTime = 0.f;
    InteractionStartLocation = FVector::ZeroVector;
	
    if (bNotify)
    {
        UpdateCurrentTarget(nullptr);
        UE_LOG(LogTemp, Log, TEXT("Harvest finished: outcome=%d reason=%d"),
            static_cast<int32>(Result.Outcome), static_cast<int32>(Result.Reason));
        OnInteractionProgressChanged.Broadcast(0.f);
    	
        if (Result.Outcome == ECPInteractionOutcome::Success) OnInteractionCompleted.Broadcast();
    	
        else OnInteractionCancelled.Broadcast();
    	
        OnHarvestSessionFinished.Broadcast(Result);
    }
	
    SessionPhase = ECPInteractionPhase::Idle;
}

void UCPInteractionComponent::UpdateResolvingHarvestMontage()
{
	if (SessionPhase != ECPInteractionPhase::Resolving || !bWaitingForHarvestMontage) return;
	
	ACPPlayerController* PC = SessionController.Get();
	UWorld* World = GetWorld();
	TSharedPtr<FCPInteractionInputProcessor> Input = PC ? PC->GetInteractionInputProcessor() : nullptr;
	const UCPHealthComponent* Health = IsValid(GetOwner())
		? GetOwner()->FindComponentByClass<UCPHealthComponent>() : nullptr;
	
	if (!IsValid(GetOwner()) || !PC || PC->GetPawn() != GetOwner() || !World
		|| !Input.IsValid() || !Input->IsViewportFocused() || World->IsPaused()
		|| IsInteractionBlocked() || (Health && Health->IsDead()))
	{
		StopResolvingHarvestMontage();
		CompleteCustomSession(true);
		
		return;
	}
	
	UAnimInstance* Anim = ResolvingAnimInstance.Get();
	USkeletalMeshComponent* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	FAnimMontageInstance* Instance = Anim ? Anim->GetMontageInstanceForID(ResolvingMontageInstanceId) : nullptr;
	
	if (!Mesh || Mesh->GetAnimInstance() != Anim || !Instance || !Instance->IsValid())
		CompleteCustomSession(true);
}

void UCPInteractionComponent::StopResolvingHarvestMontage()
{
	UAnimInstance* Anim = ResolvingAnimInstance.Get();
	UAnimMontage* Montage = ResolvingMontage.Get();
	FAnimMontageInstance* Active = Anim && Montage ? Anim->GetActiveInstanceForMontage(Montage) : nullptr;
	
	if (Active && Active->GetInstanceID() == ResolvingMontageInstanceId)
		Anim->Montage_Stop(0.f, Montage);
}