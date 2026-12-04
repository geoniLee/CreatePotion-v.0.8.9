// CPPotionActor.cpp

#include "Lab/Actor/CPPotionActor.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Data/CPForageableItemData.h"
#include "Data/CPTagDefinitionTypes.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"
#include "Items/Potion/CPPotionImpactComponent.h"
#include "Lab/Component/Interact/CPThrowableComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Settings/CPDTSettings.h"

ACPPotionActor::ACPPotionActor():
    CollisionDisabledDuration(0.5f),
    ColorTransitionDuration(1.f), 
    ColorHoldDuration(2.f), 
    TransitionNeutralizeStrength(0.2f), 
    ColorIndex(0), 
    RemainingTime(0.f), 
    bTransitioning(false), 
    bExplosionTriggered(false)
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    PotionImpactComponent = CreateDefaultSubobject<UCPPotionImpactComponent>(TEXT("PotionImpact"));
}

void ACPPotionActor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UpdatePotionVisual(DeltaTime);
}

void ACPPotionActor::BeginPlay()
{
    Super::BeginPlay();

    if (IsValid(StaticMeshComponent))
    {
        StaticMeshComponent->OnComponentBeginOverlap.AddUniqueDynamic(this, &ACPPotionActor::HandleMeshBeginOverlap);
    }
}

void ACPPotionActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (IsValid(StaticMeshComponent))
    {
        StaticMeshComponent->OnComponentBeginOverlap.RemoveDynamic(this, &ACPPotionActor::HandleMeshBeginOverlap);
    }

    Super::EndPlay(EndPlayReason);
}

void ACPPotionActor::HandleMeshBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    // 던져서 날아가는 중에 물에 들어갔을 때만 처리한다.
    if (bExplosionTriggered || !IsValid(PotionImpactComponent) || !PotionImpactComponent->IsImpactProcessingEnabled())
    {
        return;
    }

    if (!IsValid(StaticMeshComponent) || !UCPPotionImpactComponent::IsWaterSurfaceComponent(OtherComp))
    {
        return;
    }

    // 겹침은 물에 들어간 뒤에 통지되므로, 물 충돌체를 위에서 아래로 훑어 수면 위치를 구한다.
    constexpr float SurfaceTraceHalfHeight = 300.f;
    const FVector PotionLocation = StaticMeshComponent->GetComponentLocation();
    const FVector TraceStart = PotionLocation + FVector(0.f, 0.f, SurfaceTraceHalfHeight);
    const FVector TraceEnd = PotionLocation - FVector(0.f, 0.f, SurfaceTraceHalfHeight);

    FHitResult SurfaceHit;
    const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PotionWaterSurface), false);
    const bool bFoundSurface = OtherComp->LineTraceComponent(SurfaceHit, TraceStart, TraceEnd, QueryParams)
        && !SurfaceHit.bStartPenetrating;

    const FVector SurfacePoint = bFoundSurface ? FVector(SurfaceHit.ImpactPoint) : PotionLocation;

    FHitResult WaterHit(OtherActor, OtherComp, SurfacePoint, FVector::UpVector);
    WaterHit.bBlockingHit = true;

    // 여기부터는 땅에 맞았을 때와 같은 경로다. 이 안에서 포션이 파괴될 수 있으므로 마지막에 부른다.
    HandleThrownImpact(OtherActor, WaterHit);
}

void ACPPotionActor::InitializeFromItemData(UCPForageableItemData* ItemData, const TArray<FGameplayTag>& EffectTags)
{
    Super::InitializeFromItemData(ItemData, EffectTags);

    // 상호작용 UI에 효과 태그가 반영된 포션 이름 표시 (슬롯 UI와 동일한 이름 규칙)
    if (IsValid(InteractableComponent))
    {
        InteractableComponent->SetTargetName(FName(*GetWorkingIngredient().GetDisplayName().ToString()));
    }
    ApplyPotionVisual();
}

void ACPPotionActor::ApplySpawnImpulse(const FVector& SpawnImpulse)
{
    if (!IsValid(StaticMeshComponent)) return;
    
    StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    StaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
    StaticMeshComponent->SetGenerateOverlapEvents(false);
    
    StaticMeshComponent->SetLinearDamping(PostImpactLinearDamping);
    StaticMeshComponent->SetAngularDamping(PostImpactAngularDamping);
    StaticMeshComponent->WakeAllRigidBodies();
    StaticMeshComponent->AddImpulse(SpawnImpulse);
    
    FTimerHandle SpawnCollisionTimerHandle;
    GetWorldTimerManager().SetTimer(
        SpawnCollisionTimerHandle, this, &ACPPotionActor::EnableSpawnCollision, CollisionDisabledDuration, false);
    
    SetPropState(ECPThrowablePropState::Dropped);
    StartRestCheck();
}

void ACPPotionActor::HandleThrowStarted(AActor* Thrower)
{
    Super::HandleThrowStarted(Thrower);
    if (!IsValid(PotionImpactComponent)) return;

    APawn* ThrowingPawn = Cast<APawn>(Thrower);
    if (!IsValid(ThrowingPawn)) return;
    
    // Impact 처리
    PotionImpactComponent->EnableImpactProcessing(ThrowingPawn);
}

void ACPPotionActor::HandleThrownImpact(AActor* OtherActor, const FHitResult& HitResult)
{
    Super::HandleThrownImpact(OtherActor, HitResult);

    if (bExplosionTriggered || !IsValid(PotionImpactComponent)) return;
    
    // 플레이어 제외
    if (IsValid(OtherActor) && OtherActor == LastThrower.Get()) return;

    // 포션 컴포넌트에서 첫 Impact시 폭발로 넘어감
    if (!PotionImpactComponent->TryTriggerPotionImpact(HitResult, GetWorkingIngredient().CurrentEffects)) return;

    TriggerPotionExplosion(HitResult);
}

void ACPPotionActor::TriggerPotionExplosion(const FHitResult& HitResult)
{
    if (bExplosionTriggered) return;
    bExplosionTriggered = true;

    // Base의 정지 확인 타이머 중단
    StopRestCheck();

    if (IsValid(PotionImpactComponent))
    {
        PotionImpactComponent->DisableImpactProcessing();
    }

    if (IsValid(StaticMeshComponent))
    {
        StaticMeshComponent->SetPhysicsLinearVelocity(FVector::ZeroVector);
        StaticMeshComponent->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
        StaticMeshComponent->SetSimulatePhysics(false);
        StaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        StaticMeshComponent->SetGenerateOverlapEvents(false);
        StaticMeshComponent->SetVisibility(false, true);
    }

    SetActorEnableCollision(false);
    
    if (IsValid(ExplosionSystem)){
        UNiagaraComponent* ExplosionComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), ExplosionSystem, HitResult.ImpactPoint, HitResult.ImpactNormal.Rotation(), FVector(0.5f));
        
        if (IsValid(ExplosionComponent)){
            ExplosionComponent->SetVariableLinearColor(TEXT("User.CurrentColor"), CurrentVisualColors.LiquidColor01);
        }
    }    
    
    K2_OnPotionExploded(HitResult);
    Destroy();
}

void ACPPotionActor::ApplyPotionVisual()
{
    UNiagaraComponent* LiquidNiagaraComponent = 
        Cast<UNiagaraComponent>(LiquidNiagaraComponentReference.GetComponent(this));
    if (!IsValid(LiquidNiagaraComponent) || !IsValid(LiquidMaterial) || WorkingIngredient.CurrentEffects.IsEmpty()) return;
    
    const UCPDTSettings* DTSettings = GetDefault<UCPDTSettings>();
    if (!DTSettings) return;
    
    UDataTable* TagDefinitionTable = DTSettings->TagDefinitionTable.LoadSynchronous();
    if (!TagDefinitionTable) return;   
    
    TArray<FCPTagDefinitionRow*> Rows;
    TagDefinitionTable->GetAllRows<FCPTagDefinitionRow>(TEXT("PotionVisualTagDefinition"), Rows);
    
    VisualColors.Reset();
    
    // 보유한 Tag 별 Color 저장
    for (const FGameplayTag& Tag : WorkingIngredient.CurrentEffects){
        if (!Tag.IsValid()) continue;
        
        for (const FCPTagDefinitionRow* Row : Rows){
            if (!Row || Row->Tag != Tag) continue;
            
            VisualColors.Add({Row->LiquidColor01, Row->LiquidColor02, Row->SurfaceColor01});
            break;
        }
    }
    
    DynamicLiquidMaterial = UMaterialInstanceDynamic::Create(LiquidMaterial, this);
    if (!IsValid(DynamicLiquidMaterial)) return;

    CurrentVisualColors = VisualColors[0];

    ApplyLiquidMaterialColors();
    LiquidNiagaraComponent->SetVariableMaterial(TEXT("User.Material"), DynamicLiquidMaterial);

    SetActorTickEnabled(WorkingIngredient.CurrentEffects.Num() > 1);
}

void ACPPotionActor::UpdatePotionVisual(float DeltaTime)
{
    // MI가 없거나 Tag(색)가 1개인 경우
    if (!IsValid(DynamicLiquidMaterial) || VisualColors.Num() <= 1){
        SetActorTickEnabled(false);
        return;
    }

    RemainingTime -= DeltaTime;
    
    if (!bTransitioning){
        if (RemainingTime > 0.f) return;
        
        RemainingTime = ColorTransitionDuration;
        bTransitioning = true;
    }

    const int32 NextColorIndex = (ColorIndex + 1) % VisualColors.Num();
    
    const FCPPotionVisualColors& FromColor = VisualColors[ColorIndex];
    const FCPPotionVisualColors& ToColor = VisualColors[NextColorIndex];
    
    const float Alpha = ColorTransitionDuration > 0.f
        ? FMath::Clamp(1.f - RemainingTime / ColorTransitionDuration, 0.f, 1.f) : 1.f;
    
    // 2가지 Tag 색 변경
    CurrentVisualColors.LiquidColor01 = FMath::Lerp(FromColor.LiquidColor01, ToColor.LiquidColor01, Alpha);
    CurrentVisualColors.LiquidColor02 = FMath::Lerp(FromColor.LiquidColor02, ToColor.LiquidColor02, Alpha);
    CurrentVisualColors.SurfaceColor01 = FMath::Lerp(FromColor.SurfaceColor01, ToColor.SurfaceColor01, Alpha);

    const float NeutralizeAlpha = FMath::Sin(Alpha * PI) * TransitionNeutralizeStrength;

    // 색의 휘도 값
    const float LiquidColor01Gray = CurrentVisualColors.LiquidColor01.GetLuminance();
    const float LiquidColor02Gray = CurrentVisualColors.LiquidColor02.GetLuminance();
    const float SurfaceColor01Gray = CurrentVisualColors.SurfaceColor01.GetLuminance();

    // 색 전환 시 채도를 살짝 낮춤
    CurrentVisualColors.LiquidColor01 = FLinearColor(
        FMath::Lerp(CurrentVisualColors.LiquidColor01.R, LiquidColor01Gray, NeutralizeAlpha),
        FMath::Lerp(CurrentVisualColors.LiquidColor01.G, LiquidColor01Gray, NeutralizeAlpha),
        FMath::Lerp(CurrentVisualColors.LiquidColor01.B, LiquidColor01Gray, NeutralizeAlpha),
        CurrentVisualColors.LiquidColor01.A);

    CurrentVisualColors.LiquidColor02 = FLinearColor(
        FMath::Lerp(CurrentVisualColors.LiquidColor02.R, LiquidColor02Gray, NeutralizeAlpha),
        FMath::Lerp(CurrentVisualColors.LiquidColor02.G, LiquidColor02Gray, NeutralizeAlpha),
        FMath::Lerp(CurrentVisualColors.LiquidColor02.B, LiquidColor02Gray, NeutralizeAlpha),
        CurrentVisualColors.LiquidColor02.A);

    CurrentVisualColors.SurfaceColor01 = FLinearColor(
        FMath::Lerp(CurrentVisualColors.SurfaceColor01.R, SurfaceColor01Gray, NeutralizeAlpha),
        FMath::Lerp(CurrentVisualColors.SurfaceColor01.G, SurfaceColor01Gray, NeutralizeAlpha),
        FMath::Lerp(CurrentVisualColors.SurfaceColor01.B, SurfaceColor01Gray, NeutralizeAlpha),
        CurrentVisualColors.SurfaceColor01.A);

    ApplyLiquidMaterialColors();

    if (RemainingTime <= 0.f)
    {
        ColorIndex = NextColorIndex;
        CurrentVisualColors = VisualColors[ColorIndex];

        ApplyLiquidMaterialColors();

        RemainingTime = ColorHoldDuration;
        bTransitioning = false;
    }
}

void ACPPotionActor::ApplyLiquidMaterialColors() const
{
    if (!IsValid(DynamicLiquidMaterial)) return;

    DynamicLiquidMaterial->SetVectorParameterValue(TEXT("Liquid_Color01"), CurrentVisualColors.LiquidColor01);
    DynamicLiquidMaterial->SetVectorParameterValue(TEXT("Liquid_Color02"), CurrentVisualColors.LiquidColor02);
    DynamicLiquidMaterial->SetVectorParameterValue(TEXT("Surface_Color01"), CurrentVisualColors.SurfaceColor01);
}

void ACPPotionActor::EnableSpawnCollision()
{
    if (!IsValid(StaticMeshComponent)) return;
    
    StaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
    StaticMeshComponent->SetGenerateOverlapEvents(true);
}
