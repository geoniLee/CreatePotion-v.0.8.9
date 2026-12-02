// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/CPTrajectoryPreviewComponent.h"

#include "Character/CPCarryComponent.h"
#include "Character/GAS/Abilities/GA_CPThrowProp.h"
#include "Lab/Actor/CPThrowablePropBase.h"
#include "CollisionQueryParams.h"
#include "GameFramework/Pawn.h"
#include "Components/DecalComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Items/Potion/CPPotionImpactComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

UCPTrajectoryPreviewComponent::UCPTrajectoryPreviewComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCastShadow(false);
	SetHiddenInGame(true);
	SetVisibility(false);
	
	ThrowAbilityClass = UGA_CPThrowProp::StaticClass();
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/CreatePotion/Character/Player/Materials/M_ThrowImpactGuide.M_ThrowImpactGuide"));
	ImpactMaterial = Material.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Range(TEXT("/Game/CreatePotion/Character/Player/Materials/M_ThrowEffectRange.M_ThrowEffectRange"));
	EffectRangeMaterial = Range.Object;
}

void UCPTrajectoryPreviewComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	CarryComponent = OwnerActor->FindComponentByClass<UCPCarryComponent>();
	if (!IsValid(CarryComponent))
	{
		UE_LOG(LogTemp, Warning, TEXT("[TrajectoryPreview] %s에 CarryComponent가 없습니다."), *GetNameSafe(OwnerActor));
		return;
	}

	CarryComponent->OnHeldPropChanged.AddUniqueDynamic(this, &UCPTrajectoryPreviewComponent::HandleHeldPropChanged);

	// BeginPlay 전에 이미 무언가를 들고 있는 경우까지 초기 동기화
	HandleHeldPropChanged(CarryComponent->GetHeldProp());
}

void UCPTrajectoryPreviewComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(CarryComponent))
	{
		CarryComponent->OnHeldPropChanged.RemoveDynamic(this, &UCPTrajectoryPreviewComponent::HandleHeldPropChanged);
	}

	DeactivatePreview();
	if (IsValid(ImpactMarker))
	{
		ImpactMarker->DestroyComponent();
		ImpactMarker = nullptr;
	}
	if (EffectRangeMarker)
	{
		EffectRangeMarker->DestroyComponent();
		EffectRangeMarker = nullptr;
		EffectRangeInstance = nullptr;
	}
	for (USplineMeshComponent* Segment : PreviewSegments)
	{
		Segment->DestroyComponent();
	}
	PreviewSegments.Reset();
	CarryComponent = nullptr;

	Super::EndPlay(EndPlayReason);
}

void UCPTrajectoryPreviewComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (!IsValid(HeldProp))
	{
		DeactivatePreview();
		return;
	}

	UpdatePreview();
}

void UCPTrajectoryPreviewComponent::HandleHeldPropChanged(ACPThrowablePropBase* NewHeldProp)
{
	if (!IsValid(NewHeldProp))
	{
		DeactivatePreview();
		return;
	}

	// 상태만 동기화, 프리뷰 활성화는 조준 GA에서 실행
	HeldProp = NewHeldProp;
	CachedPredictionRadius = ResolvePredictionRadius(HeldProp);
}

void UCPTrajectoryPreviewComponent::ActivatePreview(ACPThrowablePropBase* InHeldProp)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!IsValid(InHeldProp) || !Pawn || !Pawn->IsLocallyControlled() || !IsValid(CarryComponent))
	{
		DeactivatePreview();
		return;
	}

	HeldProp = InHeldProp;
	CachedPredictionRadius = ResolvePredictionRadius(HeldProp);
	CreatePreviewSegments();
	SetComponentTickEnabled(true);
	UpdatePreview();
}

void UCPTrajectoryPreviewComponent::DeactivatePreview()
{
	SetComponentTickEnabled(false);
	HidePreviewSegments();
	if (EffectRangeMarker) EffectRangeMarker->SetVisibility(false);
	if (IsValid(ImpactMarker))
	{
		ImpactMarker->SetVisibility(false);
	}
	CachedPredictionRadius = DefaultPredictionRadius;
	HeldProp = nullptr;
}

float UCPTrajectoryPreviewComponent::ResolvePredictionRadius(const ACPThrowablePropBase* InHeldProp) const
{
	if (!IsValid(InHeldProp))
	{
		return DefaultPredictionRadius;
	}

	const UPrimitiveComponent* CollisionComponent =
		Cast<UPrimitiveComponent>(InHeldProp->GetRootComponent());

	if (!IsValid(CollisionComponent))
	{
		return DefaultPredictionRadius;
	}

	const float ShortestExtent = CollisionComponent->Bounds.BoxExtent.GetMin();
	if (!FMath::IsFinite(ShortestExtent) || ShortestExtent <= KINDA_SMALL_NUMBER)
	{
		return DefaultPredictionRadius;
	}

	return ShortestExtent;
}

bool UCPTrajectoryPreviewComponent::PredictTrajectory(TArray<FVector>& Path, FHitResult& OutHit) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const UGA_CPThrowProp* Ability = ThrowAbilityClass.GetDefaultObject();
	const UPrimitiveComponent* Body = IsValid(HeldProp) ? Cast<UPrimitiveComponent>(HeldProp->GetRootComponent()) : nullptr;
	if (!Pawn || !Pawn->IsLocallyControlled() || !Ability || !Body || !IsValid(CarryComponent))
	{
		return false;
	}

	const FVector Direction = Ability->CalculateThrowDirection(Pawn, Cast<APlayerController>(Pawn->GetController()));
	const float Speed = Ability->GetResolvedThrowSpeed(*CarryComponent, Direction);
	if (Direction.IsNearlyZero() || Speed <= 0.f)
	{
		return false;
	}

	FVector Position, Velocity;
	HeldProp->CalculateThrowLaunch(*Pawn, Direction, Speed, Position, Velocity);
	Path.Add(Position);
	const UWorld* World = GetWorld();
	const FVector Gravity(0, 0, Body->IsGravityEnabled() ? World->GetGravityZ() : 0.f);
	const FCollisionShape Shape = FCollisionShape::MakeSphere(CachedPredictionRadius);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ThrowImpactGuide), false, Pawn);
	Query.AddIgnoredActor(HeldProp);
	const FCollisionResponseParams Responses(Body->GetCollisionResponseToChannels());

	// Match Chaos integration order: gravity, linear damping, position. First blocking contact wins.
	constexpr float Step = 1.f / 30.f;
	const int32 Steps = FMath::CeilToInt(FMath::Clamp(MaxPredictionTime, 0.1f, 10.f) / Step);
	const float Drag = FMath::Max(0.f, 1.f - HeldProp->GetFlightLinearDamping() * Step);
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		Velocity = (Velocity + Gravity * Step) * Drag;
		const FVector Next = Position + Velocity * Step;
		// 물은 포션을 막지 않고 겹치기만 한다. 겹침까지 받아 수면에서도 끝나게 한다.
		TArray<FHitResult> Hits;
		World->SweepMultiByChannel(Hits, Position, Next, FQuat::Identity, Body->GetCollisionObjectType(), Shape, Query, Responses);
		for (const FHitResult& Hit : Hits)
		{
			const bool bWaterSurface = !Hit.bBlockingHit && !Hit.bStartPenetrating
				&& UCPPotionImpactComponent::IsWaterSurfaceComponent(Hit.GetComponent());

			if (bWaterSurface || Hit.IsValidBlockingHit())
			{
				OutHit = Hit;
				Path.Add(Hit.Location);
				return true;
			}

			// 시작부터 겹친 막힘은 기존과 같이 탄착 없음으로 끝낸다.
			if (Hit.bBlockingHit)
			{
				OutHit = Hit;
				return false;
			}
		}
		Path.Add(Next);
		Position = Next;
	}
	return false;
}

void UCPTrajectoryPreviewComponent::UpdatePreview()
{
	TArray<FVector> Path;
	FHitResult Hit;
	const bool bHasImpact = PredictTrajectory(Path, Hit);
	UpdatePreviewSegments(Path);
	if (bHasImpact)
	{
		UpdateMarkers(Hit);
	}
	else
	{
		if (ImpactMarker) ImpactMarker->SetVisibility(false);
		if (EffectRangeMarker) EffectRangeMarker->SetVisibility(false);
	}
}

UDecalComponent* UCPTrajectoryPreviewComponent::CreateMarker(UMaterialInterface* Material, FName Name)
{
	UDecalComponent* Marker = NewObject<UDecalComponent>(GetOwner(), Name, RF_Transient);
	Marker->SetupAttachment(this);
	Marker->SetAbsolute(true, true, true);
	Marker->SetDecalMaterial(Material);
	Marker->SetFadeScreenSize(0.f);
	Marker->RegisterComponent();
	return Marker;
}

void UCPTrajectoryPreviewComponent::UpdateMarkers(const FHitResult& Hit)
{
	const FRotator Rotation = (-Hit.ImpactNormal).Rotation();
	if (ImpactMaterial)
	{
		if (!ImpactMarker)
		{
			ImpactMarker = CreateMarker(ImpactMaterial, TEXT("ThrowImpactMarker"));
			ImpactMarker->DecalSize = FVector(ImpactMarkerRadius);
			ImpactMarker->MarkRenderStateDirty();
		}
		ImpactMarker->SetWorldLocationAndRotation(Hit.ImpactPoint, Rotation);
		ImpactMarker->SetVisibility(true);
	}

	const UCPPotionImpactComponent* Impact = HeldProp->FindComponentByClass<UCPPotionImpactComponent>();
	const float Radius = Impact ? Impact->GetEffectRadius(HeldProp->GetWorkingIngredient().CurrentEffects) : 0.f;
	if (Radius <= 0.f || !EffectRangeMaterial)
	{
		if (EffectRangeMarker) EffectRangeMarker->SetVisibility(false);
		return;
	}
	if (!EffectRangeMarker)
	{
		EffectRangeInstance = UMaterialInstanceDynamic::Create(EffectRangeMaterial, this);
		EffectRangeMarker = CreateMarker(EffectRangeInstance, TEXT("ThrowEffectRange"));
	}
	// Volume encloses the gameplay sphere. The material draws its intersection with the receiving surface.
	const FVector Extent(Radius + 4.f);
	if (!EffectRangeMarker->DecalSize.Equals(Extent))
	{
		EffectRangeMarker->DecalSize = Extent;
		EffectRangeMarker->MarkRenderStateDirty();
		EffectRangeInstance->SetScalarParameterValue(TEXT("EffectRadius"), Radius);
	}
	EffectRangeInstance->SetVectorParameterValue(TEXT("ImpactCenter"), FLinearColor(Hit.ImpactPoint));
	EffectRangeMarker->SetWorldLocationAndRotation(Hit.ImpactPoint, Rotation);
	EffectRangeMarker->SetVisibility(true);
}

void UCPTrajectoryPreviewComponent::CreatePreviewSegments()
{
	if (!PreviewSegments.IsEmpty() || !IsValid(PreviewSegmentMesh))
	{
		return;
	}

	AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return;
	}

	PreviewSegments.Reserve(MaxPreviewSegments);

	for (int32 SegmentIndex = 0; SegmentIndex < MaxPreviewSegments; ++SegmentIndex)
	{
		const FName SegmentName(*FString::Printf(TEXT("TrajectoryPreviewSegment_%02d"), SegmentIndex));
		USplineMeshComponent* PreviewSegment = NewObject<USplineMeshComponent>(OwnerActor, SegmentName, RF_Transient);

		if (!IsValid(PreviewSegment))
		{
			continue;
		}

		OwnerActor->AddInstanceComponent(PreviewSegment);
		PreviewSegment->SetupAttachment(this);
		PreviewSegment->SetMobility(EComponentMobility::Movable);
		PreviewSegment->SetStaticMesh(PreviewSegmentMesh);
		PreviewSegment->SetForwardAxis(ESplineMeshAxis::X, false);
		PreviewSegment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PreviewSegment->SetGenerateOverlapEvents(false);
		PreviewSegment->SetCanEverAffectNavigation(false);
		PreviewSegment->SetCastShadow(false);

		if (PreviewMaterial)
		{
			PreviewSegment->SetMaterial(0, PreviewMaterial);
		}

		PreviewSegment->SetHiddenInGame(true);
		PreviewSegment->SetVisibility(false);
		PreviewSegment->RegisterComponent();

		PreviewSegments.Add(PreviewSegment);
	}
}

void UCPTrajectoryPreviewComponent::UpdatePreviewSegments(const TArray<FVector>& Path)
{
	if (Path.Num() < 2 || PreviewSegments.IsEmpty())
	{
		HidePreviewSegments();
		return;
	}
	SetSplinePoints(Path, ESplineCoordinateSpace::World);
	int32 Apex = 0;
	for (int32 Index = 1; Index < Path.Num() && Path[Index].Z > Path[Apex].Z; ++Index)
	{
		Apex = Index;
	}
	const float End = FMath::Min(GetSplineLength(), FMath::Clamp(GetDistanceAlongSplineAtSplinePoint(Apex) + PostApexPredictionLength, MinPredictionLength, MaxPredictionLength));
	const float Start = FMath::Min(PreviewStartDistance, End);
	if (End - Start <= KINDA_SMALL_NUMBER)
	{
		HidePreviewSegments();
		return;
	}
	const float SegmentLength = (End - Start) / PreviewSegments.Num();
	const FVector2D Scale(PreviewLineScale, PreviewLineScale);
	for (int32 Index = 0; Index < PreviewSegments.Num(); ++Index)
	{
		USplineMeshComponent* Segment = PreviewSegments[Index];
		const float A = Start + Index * SegmentLength;
		const float B = A + SegmentLength;
		const auto Space = ESplineCoordinateSpace::Local;
		Segment->SetStartScale(Scale, false);
		Segment->SetEndScale(Scale, false);
		Segment->SetStartAndEnd(GetLocationAtDistanceAlongSpline(A, Space), GetDirectionAtDistanceAlongSpline(A, Space) * SegmentLength, GetLocationAtDistanceAlongSpline(B, Space), GetDirectionAtDistanceAlongSpline(B, Space) * SegmentLength);
		Segment->SetHiddenInGame(false);
		Segment->SetVisibility(true);
	}
}

void UCPTrajectoryPreviewComponent::HidePreviewSegments()
{
	for (USplineMeshComponent* PreviewSegment : PreviewSegments)
	{
		if (!IsValid(PreviewSegment))
		{
			continue;
		}

		PreviewSegment->SetHiddenInGame(true);
		PreviewSegment->SetVisibility(false);
	}
}
