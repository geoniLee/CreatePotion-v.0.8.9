#include "Field/Actor/CPRuinsMovingObstacle.h"

#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InterpToMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ACPRuinsMovingObstacle::ACPRuinsMovingObstacle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	ObstacleCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("ObstacleCollision"));
	SetRootComponent(ObstacleCollision);
	ObstacleCollision->SetBoxExtent(FVector(50.f));
	ObstacleCollision->SetMobility(EComponentMobility::Movable);
	ObstacleCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ObstacleCollision->SetCollisionObjectType(ECC_WorldDynamic);
	ObstacleCollision->SetCollisionResponseToAllChannels(ECR_Block);
	ObstacleCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ObstacleCollision->SetGenerateOverlapEvents(true);
	ObstacleCollision->SetCanEverAffectNavigation(false);
	Root->SetupAttachment(ObstacleCollision);
	Root->SetMobility(EComponentMobility::Movable);

	ObstacleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ObstacleMesh"));
	ObstacleMesh->SetupAttachment(ObstacleCollision);
	ObstacleMesh->SetMobility(EComponentMobility::Movable);
	ObstacleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ObstacleMesh->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		ObstacleMesh->SetStaticMesh(CubeMesh.Object);
	}

	ObstacleMovement = CreateDefaultSubobject<UInterpToMovementComponent>(TEXT("ObstacleMovement"));
	ObstacleMovement->SetUpdatedComponent(ObstacleCollision);
	ObstacleMovement->BehaviourType = EInterpToBehaviourType::PingPong;
	ObstacleMovement->bSweep = true;
	ObstacleMovement->bPauseOnImpact = false;
}

void ACPRuinsMovingObstacle::BeginPlay()
{
	Super::BeginPlay();
	if (bWalkablePlatform)
	{
		ObstacleCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		// 이동 스윕은 유지하면서 물리 바디가 위치 차이로 속도를 계산하지 않게 한다.
		ObstacleMovement->TeleportType = ETeleportType::TeleportPhysics;
		AddTickPrerequisiteComponent(ObstacleMovement);
		SetActorTickEnabled(true);
	}
	if (!HasAuthority()) return;

	if (!bWalkablePlatform)
	{
		ObstacleCollision->OnComponentBeginOverlap.AddDynamic(this, &ACPRuinsMovingObstacle::HandlePawnOverlap);
	}
	if (FreezeDuration <= 0.f) return;

	if (!bWalkablePlatform)
	{
		ObstacleCollision->OnComponentEndOverlap.AddDynamic(this, &ACPRuinsMovingObstacle::HandlePawnEndOverlap);
	}
	OriginalMaterial = ObstacleMesh->GetMaterial(0);
	FreezeEventTags.AddTag(FGameplayTag::RequestGameplayTag(TEXT("Potion.Effect.Freeze")));
	FreezeEventHandle = AbilitySystemComponent->AddGameplayEventTagContainerDelegate(FreezeEventTags,
		FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &ACPRuinsMovingObstacle::HandleFreezeEvent));
}

void ACPRuinsMovingObstacle::SetRuinsMovementActive(bool bActive)
{
	ObstacleMovement->SetComponentTickEnabled(bActive);
	if (bActive)
	{
		ObstacleMovement->RestartMovement(1.f);
	}
}

void ACPRuinsMovingObstacle::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (FreezeEventHandle.IsValid())
	{
		AbilitySystemComponent->RemoveGameplayEventTagContainerDelegate(FreezeEventTags, FreezeEventHandle);
		GetWorldTimerManager().ClearTimer(FreezeTimer);
	}

	Super::EndPlay(EndPlayReason);
}

void ACPRuinsMovingObstacle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// 왕복 이동이 끝난 뒤, 이 발판을 기반으로 움직이는 캐릭터보다 먼저 갱신한다.
	ObstacleCollision->ComponentVelocity = FVector::ZeroVector;
}

void ACPRuinsMovingObstacle::HandlePawnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character || !Character->IsPlayerControlled() || OtherComponent != Character->GetCapsuleComponent()) return;
	if (GetWorldTimerManager().IsTimerActive(FreezeTimer)) return;

	FVector Direction = ObstacleMovement->Velocity.GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = (Character->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	}
	if (Direction.IsNearlyZero())
	{
		Direction = GetActorForwardVector().GetSafeNormal2D();
	}

	Character->LaunchCharacter(Direction * KnockbackSpeed + FVector::UpVector * KnockbackUpSpeed, true, true);
}

void ACPRuinsMovingObstacle::HandlePawnEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 OtherBodyIndex)
{
	if (GetWorldTimerManager().IsTimerActive(FreezeTimer))
	{
		UpdateFrozenCollision();
	}
}

void ACPRuinsMovingObstacle::HandleFreezeEvent(FGameplayTag EventTag, const FGameplayEventData* EventData)
{
	if (!FreezeEventTags.HasTagExact(EventTag)) return;

	ObstacleMovement->SetComponentTickEnabled(false);
	GetWorldTimerManager().SetTimer(FreezeTimer, this, &ACPRuinsMovingObstacle::ResumeMovement, FreezeDuration, false);
	if (FrozenMaterial)
	{
		ObstacleMesh->SetMaterial(0, FrozenMaterial);
	}
	if (!bWalkablePlatform)
	{
		UpdateFrozenCollision();
	}
}

void ACPRuinsMovingObstacle::ResumeMovement()
{
	GetWorldTimerManager().ClearTimer(FreezeTimer);
	ObstacleCollision->SetCollisionResponseToChannel(ECC_Pawn, bWalkablePlatform ? ECR_Block : ECR_Overlap);
	ObstacleMesh->SetMaterial(0, OriginalMaterial);
	ObstacleMovement->SetComponentTickEnabled(true);
}

void ACPRuinsMovingObstacle::UpdateFrozenCollision()
{
	TArray<AActor*> OverlappingCharacters;
	ObstacleCollision->GetOverlappingActors(OverlappingCharacters, ACharacter::StaticClass());
	if (OverlappingCharacters.IsEmpty())
	{
		ObstacleCollision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
}
