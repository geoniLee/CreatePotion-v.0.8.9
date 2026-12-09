#include "Field/Actor/CPFastTravelPillar.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/CPFastTravelAreaData.h"
#include "Engine/CollisionProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Field/Component/CPFastTravelPillarComponent.h"
#include "Field/FastTravel/CPFastTravelSubsystem.h"
#include "NiagaraFunctionLibrary.h"
#include "UObject/ConstructorHelpers.h"

ACPFastTravelPillar::ACPFastTravelPillar()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionVolume"));
	SetRootComponent(InteractionVolume);
	InteractionVolume->InitBoxExtent(FVector(90.f, 90.f, 160.f));
	InteractionVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionVolume->SetCollisionObjectType(ECC_WorldDynamic);
	InteractionVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	// 상호작용 시야 검사가 안쪽 기둥 메시가 아니라 이 영역에 먼저 닿게 한다.
	InteractionVolume->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	InteractionVolume->SetGenerateOverlapEvents(false);
	InteractionVolume->SetCanEverAffectNavigation(false);

	PillarInteractable = CreateDefaultSubobject<UCPFastTravelPillarComponent>(TEXT("PillarInteractable"));
	PillarInteractable->SetupAttachment(InteractionVolume);

	PillarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PillarMesh"));
	PillarMesh->SetupAttachment(InteractionVolume);
	// 엔진 원기둥(지름·높이 100)을 지름 60, 높이 300으로 늘려 임시 기둥으로 쓴다.
	PillarMesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 3.f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PillarMesh->SetStaticMesh(CylinderMesh.Object);
	}
	// 플레이어는 막되, 상호작용 시야 검사는 InteractionVolume이 받는다.
	PillarMesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	PillarMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	ActiveLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ActiveLight"));
	ActiveLight->SetupAttachment(InteractionVolume);
	ActiveLight->SetRelativeLocation(FVector(0.f, 0.f, 180.f));
	ActiveLight->SetIntensity(5000.f);
	ActiveLight->SetAttenuationRadius(600.f);
	ActiveLight->SetLightColor(FLinearColor(0.45f, 0.8f, 1.f));
	ActiveLight->SetVisibility(false);
}

void ACPFastTravelPillar::BeginPlay()
{
	Super::BeginPlay();

	PillarInteractable->SetAreaName(GetAreaDisplayName());

	if (AreaId.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravelPillar] %s: AreaId가 비어 있습니다."), *GetName());
	}
	else
	{
		const UCPFastTravelAreaData* AreaData = UCPFastTravelAreaData::Get();
		if (!AreaData || !AreaData->FindArea(AreaId))
		{
			UE_LOG(LogTemp, Warning, TEXT("[FastTravelPillar] %s: 지역 데이터에 없는 AreaId(%s)입니다."), *GetName(), *AreaId.ToString());
		}
	}

	// 이미 해금한 지역(처음부터 열린 지역 포함)의 기둥은 알림 없이 켜진 채로 시작한다.
	const UCPFastTravelSubsystem* FastTravel = GetFastTravelSubsystem();
	const UCPFastTravelAreaData* Data = UCPFastTravelAreaData::Get();
	const FCPFastTravelArea* Area = Data ? Data->FindArea(AreaId) : nullptr;
	SetActivated((Area && Area->bUnlockedByDefault) || (FastTravel && FastTravel->IsAreaUnlocked(AreaId)));
}

FVector ACPFastTravelPillar::GetArrivalLocation() const
{
	return GetActorTransform().TransformPosition(ArrivalOffset);
}

float ACPFastTravelPillar::GetArrivalYaw() const
{
	const FVector ToPillar = GetActorLocation() - GetArrivalLocation();
	return ToPillar.IsNearlyZero() ? GetActorRotation().Yaw : ToPillar.Rotation().Yaw;
}

bool ACPFastTravelPillar::Activate()
{
	if (bActivated || AreaId.IsNone()) return false;

	UCPFastTravelSubsystem* FastTravel = GetFastTravelSubsystem();
	if (!FastTravel) return false;

	const bool bNewlyUnlocked = FastTravel->UnlockArea(AreaId, GetAreaDisplayName());
	SetActivated(true);
	if (bNewlyUnlocked && UnlockEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, UnlockEffect, GetActorLocation() - FVector(0.f, 0.f, InteractionVolume->GetScaledBoxExtent().Z), GetActorRotation());
	}
	return bNewlyUnlocked;
}

void ACPFastTravelPillar::SetActivated(bool bInActivated)
{
	bActivated = bInActivated;
	ActiveLight->SetVisibility(bActivated);
}

UCPFastTravelSubsystem* ACPFastTravelPillar::GetFastTravelSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UCPFastTravelSubsystem>() : nullptr;
}

TArray<FString> ACPFastTravelPillar::GetAreaIdOptions() const
{
	return UCPFastTravelAreaData::GetAreaIdOptions();
}

FText ACPFastTravelPillar::GetAreaDisplayName() const
{
	const UCPFastTravelAreaData* AreaData = UCPFastTravelAreaData::Get();
	if (const FCPFastTravelArea* Area = AreaData ? AreaData->FindArea(AreaId) : nullptr)
	{
		return Area->DisplayName;
	}
	return FText::FromName(AreaId);
}
