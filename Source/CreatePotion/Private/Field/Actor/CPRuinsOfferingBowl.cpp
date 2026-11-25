#include "Field/Actor/CPRuinsOfferingBowl.h"

#include "Components/BoxComponent.h"
#include "Components/CPInventoryComponent.h"
#include "Components/PointLightComponent.h"
#include "Data/CPForageableItemData.h"
#include "Engine/GameInstance.h"
#include "Field/Component/CPRuinsOfferingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Resource/System/CPResourceStateSubsystem.h"

ACPRuinsOfferingBowl::ACPRuinsOfferingBowl()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionVolume"));
	SetRootComponent(InteractionVolume);
	InteractionVolume->InitBoxExtent(FVector(100.f, 100.f, 60.f));
	InteractionVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionVolume->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	// 상호작용 시야 검사가 안쪽 그릇 메시가 아니라 이 영역에 먼저 닿게 한다.
	InteractionVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractionVolume->SetGenerateOverlapEvents(false);
	InteractionVolume->SetCanEverAffectNavigation(false);

	OfferingInteractable = CreateDefaultSubobject<UCPRuinsOfferingComponent>(TEXT("OfferingInteractable"));
	OfferingInteractable->SetupAttachment(InteractionVolume);

	FilledLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FilledLight"));
	FilledLight->SetupAttachment(InteractionVolume);
	FilledLight->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	FilledLight->SetIntensity(4000.f);
	FilledLight->SetAttenuationRadius(400.f);
	FilledLight->SetLightColor(FLinearColor(0.25f, 1.f, 0.85f));
	FilledLight->SetVisibility(false);
}

void ACPRuinsOfferingBowl::BeginPlay()
{
	Super::BeginPlay();

	if (RequiredItem)
	{
		OfferingInteractable->SetRequiredItemName(RequiredItem->DisplayName);
	}

	// 이전에 채운 그릇은 알림 없이 채워진 채로 시작한다.
	UGameInstance* GI = GetGameInstance();
	const UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	const FCPResourceNodeKey Key = MakeStateKey();
	const FCPResourceNodeState* SavedState = StateSubsystem && Key.IsValid() ? StateSubsystem->FindState(Key) : nullptr;
	SetFilled(SavedState && SavedState->RespawnAt == MAX_int64);
}

void ACPRuinsOfferingBowl::PostActorCreated()
{
	Super::PostActorCreated();

	if (!BowlId.IsValid())
	{
		BowlId = FGuid::NewGuid();
	}
}

void ACPRuinsOfferingBowl::PostEditImport()
{
	Super::PostEditImport();

	BowlId = FGuid::NewGuid();
}

bool ACPRuinsOfferingBowl::TryOffer(AActor* Interactor)
{
	if (bFilled || !RequiredItem || !IsValid(Interactor)) return false;

	UCPInventoryComponent* Inventory = Interactor->FindComponentByClass<UCPInventoryComponent>();
	if (!Inventory) return false;

	const FName ItemID = RequiredItem->GetFName();
	const int32* HeldCount = Inventory->GetItemCountsByID().Find(ItemID);
	if (!HeldCount || *HeldCount < 1) return false;
	if (!Inventory->RemoveItemByID(ItemID, 1)) return false;

	UGameInstance* GI = GetGameInstance();
	UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	const FCPResourceNodeKey Key = MakeStateKey();
	if (StateSubsystem && Key.IsValid())
	{
		StateSubsystem->GetOrCreateState(Key).RespawnAt = MAX_int64;
	}

	SetFilled(true);
	OnFilled.Broadcast();
	return true;
}

void ACPRuinsOfferingBowl::SetFilled(bool bInFilled)
{
	bFilled = bInFilled;
	FilledLight->SetVisibility(bFilled);
}

FCPResourceNodeKey ACPRuinsOfferingBowl::MakeStateKey() const
{
	FCPResourceNodeKey Key;
	Key.LevelId = FName(UGameplayStatics::GetCurrentLevelName(this, true));
	Key.SpawnerId = BowlId;
	Key.SlotIndex = 0;
	return Key;
}
