#include "Items/Potion/CPIcePlatform.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// 발판이 유지되는 시간
	constexpr float IceLifeSeconds = 10.f;
}

ACPIcePlatform::ACPIcePlatform()
{
	PrimaryActorTick.bCanEverTick = false;
	InitialLifeSpan = IceLifeSeconds;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// 지름 8 m, 두께 20 cm. 윗면이 수면보다 2 cm 위에 온다.
	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetupAttachment(GetRootComponent());
	PlatformMesh->SetRelativeLocation(FVector(0.f, 0.f, -8.f));
	PlatformMesh->SetRelativeScale3D(FVector(8.f, 8.f, 0.2f));
	PlatformMesh->SetCollisionProfileName(TEXT("BlockAll"));
	PlatformMesh->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
	PlatformMesh->SetStaticMesh(Cylinder.Object);
}
