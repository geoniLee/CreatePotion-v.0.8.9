#include "Field/Actor/CPFieldPressurePlateActor.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"

ACPFieldPressurePlateActor::ACPFieldPressurePlateActor()
{
	PlateTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("PlateTrigger"));
	PlateTrigger->SetupAttachment(Root);
	PlateTrigger->SetBoxExtent(FVector(200.f, 200.f, 30.f));

	// 캐릭터와의 겹침만 검사한다. 시야·카메라 추적과 포션은 막지 않는다.
	PlateTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PlateTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	PlateTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PlateTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PlateTrigger->SetGenerateOverlapEvents(true);
	PlateTrigger->SetCanEverAffectNavigation(false);

	// 포션이 아니라 올라선 캐릭터로 켜지므로 시간으로 꺼지지 않게 한다.
	ActiveDuration = 0.f;
}

void ACPFieldPressurePlateActor::BeginPlay()
{
	Super::BeginPlay();

	PlateTrigger->OnComponentBeginOverlap.AddDynamic(this, &ACPFieldPressurePlateActor::HandlePlateBeginOverlap);
	PlateTrigger->OnComponentEndOverlap.AddDynamic(this, &ACPFieldPressurePlateActor::HandlePlateEndOverlap);
}

void ACPFieldPressurePlateActor::HandlePlateBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	RefreshPressed();
}

void ACPFieldPressurePlateActor::HandlePlateEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	RefreshPressed();
}

void ACPFieldPressurePlateActor::RefreshPressed()
{
	TArray<AActor*> Characters;
	PlateTrigger->GetOverlappingActors(Characters, ACharacter::StaticClass());

	bool bPressed = false;

	for (AActor* Character : Characters)
	{
		if (!RequiredStateTag.IsValid())
		{
			bPressed = true;
			break;
		}

		const UAbilitySystemComponent* CharacterAbilitySystem =
			UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Character);

		if (CharacterAbilitySystem && CharacterAbilitySystem->HasMatchingGameplayTag(RequiredStateTag))
		{
			bPressed = true;
			break;
		}
	}

	SetFieldActive(bPressed);

	// 올라선 캐릭터가 있는 동안에만 상태 변화를 다시 확인한다.
	FTimerManager& TimerManager = GetWorldTimerManager();

	if (Characters.IsEmpty())
	{
		TimerManager.ClearTimer(RecheckTimerHandle);
	}
	else if (!TimerManager.IsTimerActive(RecheckTimerHandle))
	{
		TimerManager.SetTimer(
			RecheckTimerHandle, this, &ACPFieldPressurePlateActor::RefreshPressed, RecheckInterval, true);
	}
}
