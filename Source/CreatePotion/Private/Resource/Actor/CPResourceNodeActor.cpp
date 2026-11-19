#include "Resource/Actor/CPResourceNodeActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Data/CPResourceDefinition.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Resource/Component/CPHarvestComponent.h"
#include "Resource/Harvest/CPHarvestProfile.h"

namespace
{
    void StopResourceIdleComponent(USceneComponent* Component)
    {
        if (!Component) return;
        if (UNiagaraComponent* Niagara = Cast<UNiagaraComponent>(Component)) Niagara->DeactivateImmediate();
        else Component->Deactivate();
    }
}

ACPResourceNodeActor::ACPResourceNodeActor()
{
    PrimaryActorTick.bCanEverTick = false;
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    SetRootComponent(Mesh);
    HarvestComponent = CreateDefaultSubobject<UCPHarvestComponent>(TEXT("HarvestComponent"));
    HarvestComponent->SetupAttachment(Mesh);
    SpecialIdleFXComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SpecialIdleFX"));
    SpecialIdleFXComponent->SetupAttachment(Mesh);
    SpecialIdleFXComponent->SetAutoActivate(false);
    SpecialIdleFXComponent->SetVisibility(false);
}

void ACPResourceNodeActor::BeginPlay()
{
    Super::BeginPlay();
    CacheNormalIdleFX();
}

void ACPResourceNodeActor::CacheNormalIdleFX()
{
    if (bCachedNormalIdleFX) return;
    
    bCachedNormalIdleFX = true;
    TArray<USceneComponent*> Components;
    GetComponents<USceneComponent>(Components);
    
    for (USceneComponent* Component : Components)
    {
        if (!IsValid(Component) || Component == Mesh || Component == SpecialIdleFXComponent
            || !Component->ComponentHasTag(NormalIdleFXTag)) continue;
        
        FCPResourceIdleFXSnapshot Snapshot;
        Snapshot.Component = Component;
        Snapshot.bWasVisible = Component->IsVisible();
        Snapshot.bWasActive = Component->IsActive();
        NormalIdleFX.Add(Snapshot);
    }
}

void ACPResourceNodeActor::ResetIdleFX()
{
    if (SpecialIdleFXComponent)
    {
        SpecialIdleFXComponent->DeactivateImmediate();
        SpecialIdleFXComponent->SetVisibility(false);
        SpecialIdleFXComponent->SetAsset(nullptr);
    }
    
    for (const FCPResourceIdleFXSnapshot& Snapshot : NormalIdleFX)
    {
        if (USceneComponent* Component = Snapshot.Component.Get())
        {
            StopResourceIdleComponent(Component);
            Component->SetVisibility(Snapshot.bWasVisible);
        }
    }
}

void ACPResourceNodeActor::ApplyIdlePresentation(bool bSpecial)
{
    CacheNormalIdleFX();
    ResetIdleFX();
    
    if (bSpecial)
    {
        for (const FCPResourceIdleFXSnapshot& Snapshot : NormalIdleFX)
            if (USceneComponent* Component = Snapshot.Component.Get()) Component->SetVisibility(false);
        
        if (ResourceDefinition && ResourceDefinition->SpecialIdleFX)
        {
            SpecialIdleFXComponent->SetAsset(ResourceDefinition->SpecialIdleFX);
            SpecialIdleFXComponent->SetVisibility(true);
            SpecialIdleFXComponent->Activate(true);
        }
        
        return;
    }
    
    for (const FCPResourceIdleFXSnapshot& Snapshot : NormalIdleFX)
        if (USceneComponent* Component = Snapshot.Component.Get())
            if (Snapshot.bWasActive) Component->Activate(true);
}

void ACPResourceNodeActor::InitializeResource(const FCPResourceNodeKey& InNodeKey,
    UCPResourceDefinition* InDefinition, int32 InHarvestMultiplier,
    UCPHarvestProfile* InRuntimeProfile, bool bInVineProtected)
{
    NodeKey = InNodeKey;
    ResourceDefinition = InDefinition;
    HarvestMultiplier = FMath::Max(1, InHarvestMultiplier);
    ApplyDefinition();
    HarvestComponent->Initialize(NodeKey, ResourceDefinition, HarvestMultiplier,
        InRuntimeProfile, bInVineProtected);
    ApplyIdlePresentation(IsValid(InRuntimeProfile));
}

void ACPResourceNodeActor::OnAcquireFromPool_Implementation()
{
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
    // 실제 FX 활성화는 InitializeResource에서 결정한다.
}

void ACPResourceNodeActor::OnReleaseToPool_Implementation()
{
    ResetIdleFX();
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    NodeKey = FCPResourceNodeKey{};
    ResourceDefinition = nullptr;
    HarvestMultiplier = 1;
    if (HarvestComponent) HarvestComponent->Initialize(FCPResourceNodeKey{}, nullptr, 1);
    Mesh->SetStaticMesh(nullptr);
}

void ACPResourceNodeActor::ApplyDefinition()
{
    Mesh->SetStaticMesh(ResourceDefinition ? ResourceDefinition->Mesh.LoadSynchronous() : nullptr);
    
    // 풀 재사용 시 이전 자원의 응답이 남지 않도록 양쪽 값을 항상 다시 설정
    const bool bBlockPawn = ResourceDefinition && ResourceDefinition->bBlockPawn;
    Mesh->SetCollisionResponseToChannel(ECC_Pawn, bBlockPawn ? ECR_Block : ECR_Ignore);
}