#include "Field/Actor/CPFreezableWaterActor.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

ACPFreezableWaterActor::ACPFreezableWaterActor()
{
	SurfaceBox = CreateDefaultSubobject<UBoxComponent>(TEXT("SurfaceBox"));
	SurfaceBox->SetupAttachment(Root);
	SurfaceBox->SetBoxExtent(FVector(500.f, 500.f, 10.f));

	// 던진 포션(PhysicsBody)만 막는다. 캐릭터·카메라·시야 추적에는 없는 것과 같다.
	SurfaceBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SurfaceBox->SetCollisionObjectType(ECC_WorldStatic);
	SurfaceBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	SurfaceBox->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
	SurfaceBox->SetGenerateOverlapEvents(false);
	SurfaceBox->SetCanEverAffectNavigation(false);
}

bool ACPFreezableWaterActor::ExecutePotionReactionAt(const FGameplayTag& EventTag, AActor* InstigatorActor, const FVector& ImpactPoint)
{
	if (!HasAuthority() || !FreezeTags.HasTagExact(EventTag))
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World || !IcePlatformClass || IceDuration <= 0.f)
	{
		return false;
	}

	// 판 기준 좌표로 바꿔, 물가 땅이나 잔교가 아니라 수면 위에 떨어졌는지 확인한다.
	const FTransform& SurfaceTransform = SurfaceBox->GetComponentTransform();
	const FVector LocalPoint = SurfaceTransform.InverseTransformPosition(ImpactPoint);
	const FVector Extent = SurfaceBox->GetUnscaledBoxExtent();

	const bool bInsideSurface = FMath::Abs(LocalPoint.X) <= Extent.X && FMath::Abs(LocalPoint.Y) <= Extent.Y;
	const bool bNearSurface = FMath::Abs(LocalPoint.Z - Extent.Z) <= ImpactHeightTolerance;

	if (!bInsideSurface || !bNearSurface)
	{
		return false;
	}

	// 높이는 판 윗면에 맞추고 가로·세로는 포션이 떨어진 자리를 쓴다.
	const FVector SpawnLocation = SurfaceTransform.TransformPosition(FVector(LocalPoint.X, LocalPoint.Y, Extent.Z));
	const FRotator SpawnRotation(0.f, GetActorRotation().Yaw, 0.f);

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* IcePlatform = World->SpawnActor<AActor>(IcePlatformClass, SpawnLocation, SpawnRotation, SpawnParameters);
	if (!IcePlatform)
	{
		return false;
	}

	IcePlatform->SetLifeSpan(IceDuration);

	PlayStartSound();
	OnIcePlatformSpawned(IcePlatform);

	return true;
}
