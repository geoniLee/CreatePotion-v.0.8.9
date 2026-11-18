#include "Items/Potion/CPSteamCloud.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

namespace
{
	constexpr float AuthoredDuration = 5.f;
}

ACPSteamCloud::ACPSteamCloud()
{
	InitialLifeSpan = AuthoredDuration;
	SightVolume = CreateDefaultSubobject<USphereComponent>(TEXT("SightVolume"));
	SetRootComponent(SightVolume);
	SightVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SightVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	SightVolume->SetCollisionObjectType(ECC_GameTraceChannel3);
	SightVolume->SetGenerateOverlapEvents(false);
	SightVolume->SetCanEverAffectNavigation(false);

	// The bottle plays the common break effect. This proxy draws only the lingering steam.
	DensityVolume = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DensityVolume"));
	DensityVolume->SetupAttachment(SightVolume);
	DensityVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DensityVolume->SetCanEverAffectNavigation(false);
	DensityVolume->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Bounds(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Density(TEXT("/Game/CreatePotion/Items/Potion/VFX/Steam/M_SteamVolume"));
	DensityVolume->SetStaticMesh(Bounds.Object);
	DensityVolume->SetMaterial(0, Density.Object);
}

void ACPSteamCloud::BeginPlay()
{
	Super::BeginPlay();
	SightVolume->SetSphereRadius(Radius);
	if (GetNetMode() == NM_DedicatedServer) return;

	DensityVolume->SetRelativeLocation(FVector(0.f, 0.f, Radius * 0.25f));
	DensityVolume->SetRelativeScale3D(FVector(Radius / 50.f));
	if (UMaterialInstanceDynamic* Density = DensityVolume->CreateDynamicMaterialInstance(0))
	{
		Density->SetScalarParameterValue(TEXT("CloudRadius"), SightVolume->GetScaledSphereRadius());
		Density->SetScalarParameterValue(TEXT("StartTime"), GetWorld()->GetTimeSeconds());
		Density->SetScalarParameterValue(TEXT("Duration"), InitialLifeSpan);
	}
}

bool ACPSteamCloud::ObscuresSight(UWorld* World, const FVector& From, const FVector& To)
{
	// A ray starting inside a shape can miss its entry face.
	const FCollisionObjectQueryParams Clouds(ECC_GameTraceChannel3);
	return World->OverlapAnyTestByObjectType(From, FQuat::Identity, Clouds, FCollisionShape::MakeSphere(1.f))
		|| World->LineTraceTestByObjectType(From, To, Clouds);
}
