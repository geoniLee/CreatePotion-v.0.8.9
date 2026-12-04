#include "Field/Actor/CPFieldStatePassageActor.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"

ACPFieldStatePassageActor::ACPFieldStatePassageActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	BlockerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockerMesh"));
	BlockerMesh->SetupAttachment(Root);

	PassTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("PassTrigger"));
	PassTrigger->SetupAttachment(Root);
	PassTrigger->SetBoxExtent(FVector(450.f, 250.f, 50.f));
	PassTrigger->SetRelativeLocation(FVector(0.f, 0.f, 50.f));

	// 캐릭터와의 겹침만 검사한다. 시야·카메라 추적과 포션은 막지 않는다.
	PassTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PassTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	PassTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PassTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PassTrigger->SetGenerateOverlapEvents(true);
	PassTrigger->SetCanEverAffectNavigation(false);
}

void ACPFieldStatePassageActor::BeginPlay()
{
	Super::BeginPlay();

	CacheBlockingComponents();

	PassTrigger->OnComponentBeginOverlap.AddDynamic(this, &ACPFieldStatePassageActor::HandleTriggerBeginOverlap);
	PassTrigger->OnComponentEndOverlap.AddDynamic(this, &ACPFieldStatePassageActor::HandleTriggerEndOverlap);
}

void ACPFieldStatePassageActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(RecheckTimerHandle);

	for (const TWeakObjectPtr<ACharacter>& Allowed : AllowedCharacters)
	{
		SetCharacterIgnoresBlockers(Allowed.Get(), false);
	}

	AllowedCharacters.Reset();

	Super::EndPlay(EndPlayReason);
}

void ACPFieldStatePassageActor::HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	RefreshPassage();
}

void ACPFieldStatePassageActor::HandleTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	RefreshPassage();
}

void ACPFieldStatePassageActor::RefreshPassage()
{
	TArray<AActor*> Overlapping;
	PassTrigger->GetOverlappingActors(Overlapping, ACharacter::StaticClass());

	// 영역을 벗어났거나 사라진 캐릭터는 허락을 거둔다.
	for (int32 Index = AllowedCharacters.Num() - 1; Index >= 0; --Index)
	{
		ACharacter* Character = AllowedCharacters[Index].Get();
		if (Character && Overlapping.Contains(Character)) continue;

		if (Character)
		{
			SetCharacterIgnoresBlockers(Character, false);
			OnPassageAllowedChanged(Character, false);
		}

		AllowedCharacters.RemoveAtSwap(Index);
	}

	// 영역 안에서 상태 태그를 가진 캐릭터에게 허락을 준다. 한 번 준 허락은 영역을 벗어날 때까지 유지한다.
	for (AActor* Actor : Overlapping)
	{
		ACharacter* Character = Cast<ACharacter>(Actor);
		if (!Character || AllowedCharacters.Contains(TWeakObjectPtr<ACharacter>(Character))) continue;

		const UAbilitySystemComponent* CharacterAbilitySystem =
			UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Character);

		if (!CharacterAbilitySystem || !CharacterAbilitySystem->HasMatchingGameplayTag(RequiredStateTag)) continue;

		SetCharacterIgnoresBlockers(Character, true);
		AllowedCharacters.Add(Character);
		OnPassageAllowedChanged(Character, true);
	}

	// 영역 안에 캐릭터가 있는 동안에만 상태 변화를 다시 확인한다.
	FTimerManager& TimerManager = GetWorldTimerManager();

	if (Overlapping.IsEmpty())
	{
		TimerManager.ClearTimer(RecheckTimerHandle);
	}
	else if (!TimerManager.IsTimerActive(RecheckTimerHandle))
	{
		TimerManager.SetTimer(
			RecheckTimerHandle, this, &ACPFieldStatePassageActor::RefreshPassage, RecheckInterval, true);
	}
}

void ACPFieldStatePassageActor::SetCharacterIgnoresBlockers(ACharacter* Character, bool bIgnore) const
{
	UPrimitiveComponent* MoveRoot = Character ? Cast<UPrimitiveComponent>(Character->GetRootComponent()) : nullptr;
	if (!MoveRoot) return;

	for (const TWeakObjectPtr<UPrimitiveComponent>& Blocker : BlockingComponents)
	{
		UPrimitiveComponent* Component = Blocker.Get();
		if (!Component) continue;

		MoveRoot->IgnoreComponentWhenMoving(Component, bIgnore);
	}
}

void ACPFieldStatePassageActor::CacheBlockingComponents()
{
	BlockingComponents.Reset();

	TArray<UPrimitiveComponent*> Primitives;
	GetComponents(Primitives);

	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (!Primitive || Primitive == PassTrigger) continue;

		if (Primitive->IsCollisionEnabled() && Primitive->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
		{
			BlockingComponents.Add(Primitive);
		}
	}
}
