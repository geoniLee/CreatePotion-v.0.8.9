#include "Field/Actor/CPRuinsSlimeExit.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"

ACPRuinsSlimeExit::ACPRuinsSlimeExit()
{
	PrimaryActorTick.bCanEverTick = false;

	ExitTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitTrigger"));
	SetRootComponent(ExitTrigger);
	ExitTrigger->InitBoxExtent(FVector(50.f));
	ExitTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExitTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	ExitTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExitTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ExitTrigger->SetGenerateOverlapEvents(true);
	ExitTrigger->SetCanEverAffectNavigation(false);
}

void ACPRuinsSlimeExit::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		OnActorBeginOverlap.AddDynamic(this, &ACPRuinsSlimeExit::HandleExitOverlap);
	}
}

void ACPRuinsSlimeExit::HandleExitOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character || !Character->IsPlayerControlled()) return;

	const FGameplayTag SlimeTag = FGameplayTag::RequestGameplayTag(TEXT("State.Effect.Slime"));
	UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Character);
	if (!AbilitySystem || !AbilitySystem->HasMatchingGameplayTag(SlimeTag)) return;

	const FGameplayTagContainer SlimeTags(SlimeTag);
	AbilitySystem->CancelAbilities(&SlimeTags);
}
