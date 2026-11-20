#include "Field/Actor/CPFieldLaunchPadActor.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

ACPFieldLaunchPadActor::ACPFieldLaunchPadActor()
{
	LaunchTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LaunchTrigger"));
	LaunchTrigger->SetupAttachment(Root);
	LaunchTrigger->SetBoxExtent(FVector(100.f, 100.f, 30.f));

	// 캐릭터와의 겹침만 검사한다. 시야·카메라 추적과 포션은 막지 않는다.
	LaunchTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	LaunchTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	LaunchTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	LaunchTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	LaunchTrigger->SetGenerateOverlapEvents(true);
	LaunchTrigger->SetCanEverAffectNavigation(false);
}

void ACPFieldLaunchPadActor::BeginPlay()
{
	Super::BeginPlay();

	LaunchTrigger->OnComponentBeginOverlap.AddDynamic(
		this, &ACPFieldLaunchPadActor::HandleLaunchTriggerBeginOverlap);
}

void ACPFieldLaunchPadActor::HandleFieldActiveChanged(bool bNowActive)
{
	Super::HandleFieldActiveChanged(bNowActive);

	if (!bNowActive) return;

	TArray<AActor*> OverlappingActors;
	LaunchTrigger->GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());

	for (AActor* OverlappingActor : OverlappingActors)
	{
		LaunchCharacterUp(Cast<ACharacter>(OverlappingActor));
	}
}

void ACPFieldLaunchPadActor::HandleLaunchTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!IsFieldActive()) return;

	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character) return;

	// 캐릭터의 다른 컴포넌트가 겹쳐도 한 번만 쏘도록 캡슐(루트)만 받는다.
	if (OtherComp != Character->GetRootComponent()) return;

	LaunchCharacterUp(Character);
}

void ACPFieldLaunchPadActor::LaunchCharacterUp(ACharacter* Character)
{
	if (!IsValid(Character)) return;

	const UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	if (!Movement) return;

	const float Gravity = FMath::Abs(Movement->GetGravityZ());
	if (Gravity <= KINDA_SMALL_NUMBER || LaunchHeight <= 0.f) return;

	// 최고점이 LaunchHeight가 되는 초기 속도: sqrt(2 × 중력 × 높이)
	const float LaunchSpeed = FMath::Sqrt(2.f * Gravity * LaunchHeight);

	Character->LaunchCharacter(FVector(0.f, 0.f, LaunchSpeed), false, true);

	OnCharacterLaunched(Character);
}
