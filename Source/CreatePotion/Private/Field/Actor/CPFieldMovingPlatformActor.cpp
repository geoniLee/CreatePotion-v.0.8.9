#include "Field/Actor/CPFieldMovingPlatformActor.h"
#include "Components/StaticMeshComponent.h"

ACPFieldMovingPlatformActor::ACPFieldMovingPlatformActor()
{
	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetupAttachment(Root);
	PlatformMesh->SetMobility(EComponentMobility::Movable);

	// 부모가 이 컴포넌트 태그를 보고 켜진 동안에만 보이고 막게 한다.
	PlatformMesh->ComponentTags.Add(TEXT("FieldActiveOnly"));
}

void ACPFieldMovingPlatformActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsFieldActive()) return;

	MoveElapsed += DeltaSeconds;

	const float TravelAlpha = FMath::Clamp((MoveElapsed - StartDelay) / TravelDuration, 0.f, 1.f);
	const float PathLength = PointDistances.IsEmpty() ? 0.f : PointDistances.Last();

	PlatformMesh->SetRelativeLocation(GetPathLocation(PathLength * TravelAlpha));

	// 부모는 모양 전환이 끝나면 틱을 끈다. 발판이 켜져 있는 동안은 계속 움직여야 하므로 다시 켠다.
	SetActorTickEnabled(true);
}

void ACPFieldMovingPlatformActor::BeginPlay()
{
	Super::BeginPlay();

	// 경로가 비어 있으면 발판이 놓인 자리 하나를 경로로 쓴다.
	if (PathPoints.IsEmpty())
	{
		PathPoints.Add(PlatformMesh->GetRelativeLocation());
	}

	CachePathDistances();
	PlatformMesh->SetRelativeLocation(PathPoints[0]);

	// 켜져 있는 시간은 기다림·이동·머무름의 합이다. 따로 맞추다 어긋나지 않게 여기서 정한다.
	ActiveDuration = StartDelay + TravelDuration + EndHoldDuration;
}

void ACPFieldMovingPlatformActor::HandleFieldActiveChanged(bool bNowActive)
{
	if (bNowActive)
	{
		MoveElapsed = 0.f;
		PlatformMesh->SetRelativeLocation(PathPoints[0]);
	}

	Super::HandleFieldActiveChanged(bNowActive);
}

void ACPFieldMovingPlatformActor::CachePathDistances()
{
	PointDistances.Reset();

	float Distance = 0.f;

	for (int32 Index = 0; Index < PathPoints.Num(); ++Index)
	{
		if (Index > 0)
		{
			Distance += FVector::Dist(PathPoints[Index - 1], PathPoints[Index]);
		}

		PointDistances.Add(Distance);
	}
}

FVector ACPFieldMovingPlatformActor::GetPathLocation(float Distance) const
{
	for (int32 Index = 1; Index < PathPoints.Num(); ++Index)
	{
		if (Distance > PointDistances[Index] && Index < PathPoints.Num() - 1) continue;

		const float SegmentLength = PointDistances[Index] - PointDistances[Index - 1];
		const float SegmentAlpha = SegmentLength > KINDA_SMALL_NUMBER
			? FMath::Clamp((Distance - PointDistances[Index - 1]) / SegmentLength, 0.f, 1.f)
			: 1.f;

		return FMath::Lerp(PathPoints[Index - 1], PathPoints[Index], SegmentAlpha);
	}

	return PathPoints[0];
}
