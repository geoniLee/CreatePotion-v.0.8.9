#include "Resource/Component/CPHarvestComponent.h"

#include "NiagaraComponentPoolMethodEnum.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/WidgetComponent.h"
#include "UI/Widgets/Common/Interaction/CPInteractionPromptWidget.h"
#include "Animation/AnimInstance.h"
#include "Character/CPToolHarvestComponent.h"
#include "Character/CPPlayerController.h"
#include "GameFramework/Pawn.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CPInventoryComponent.h"
#include "Data/CPResourceDefinition.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "GameInstance/Subsystem/CPTimeSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Lab/Actor/CPThrowablePropBase.h"
#include "Templates/UnrealTemplate.h"
#include "Resource/Harvest/CPHarvestProfile.h"
#include "Resource/Harvest/CPHarvestTimingSession.h"
#include "Resource/Harvest/CPHarvestSequenceSession.h"
#include "Resource/Harvest/CPHarvestSustainSession.h"
#include "Resource/System/CPObjectPoolSubsystem.h"
#include "Resource/System/CPResourceStateSubsystem.h"

UCPHarvestComponent::UCPHarvestComponent() {}

void UCPHarvestComponent::Initialize(const FCPResourceNodeKey& InNodeKey,
    UCPResourceDefinition* InDefinition, int32 InHarvestMultiplier,
    UCPHarvestProfile* InRuntimeProfile, bool bInVineProtected)
{
    ++ResourceRevision;
    NodeKey = InNodeKey;
    ResourceDefinition = InDefinition;
    RuntimeHarvestProfile = IsToolResource() ? nullptr : InRuntimeProfile;
    CurrentResourceHealth = IsToolResource() ? GetResourceMaxHealth() : 0.f;
    bVineProtected = bInVineProtected;
    HarvestMultiplier = FMath::Max(1, InHarvestMultiplier);
    bHarvestCommitted = false;
    TargetName = NAME_None;
    InteractionPrompt = FText::GetEmpty();
    InteractionDuration = 0.f;
    
    if (IsValid(ResourceDefinition) && IsValid(ResourceDefinition->HarvestData.HarvestedItem))
    {
        TargetName = FName(*ResourceDefinition->HarvestData.HarvestedItem->DisplayName.ToString());
        InteractionDuration = ResourceDefinition->HarvestData.HarvestDuration;
    }
    
    if (IsToolResource())
    {
        InteractionDuration = 0.f;
        UpdateToolPrompt();
    }
    if (InteractionWidgetComp)
        if (UCPInteractionPromptWidget* UI = Cast<UCPInteractionPromptWidget>(InteractionWidgetComp->GetUserWidgetObject()))
            UI->SetInputKeyVisible(true);
    
    RefreshUI();
}

void UCPHarvestComponent::BeginFocus(AActor* Interactor)
{
    if (CanInteract(Interactor) && IsValid(ResourceDefinition->HarvestData.HarvestedItem))
        InteractionPrompt = FText::FromString(TEXT("채집하기"));
    
    if (IsToolResource()) UpdateToolPrompt();
    
    if (InteractionWidgetComp)
        if (UCPInteractionPromptWidget* UI = Cast<UCPInteractionPromptWidget>(InteractionWidgetComp->GetUserWidgetObject()))
            UI->SetInputKeyVisible(true);
    
    Super::BeginFocus(Interactor);
}

bool UCPHarvestComponent::CanInteract(AActor* Interactor) const
{
    if (!CanHarvest()) return false;
    if (!IsToolResource()) return true;
    if (!IsValid(Interactor)) return false;
    
    const UCPToolHarvestComponent* Tool = Interactor->FindComponentByClass<UCPToolHarvestComponent>();
    return Tool && Tool->FindUsableToolIndex(this) != INDEX_NONE;
}

bool UCPHarvestComponent::CanHarvest() const
{
    if (bHarvestCommitted || bCommitInProgress || !IsValid(ResourceDefinition)
        || !IsValid(ResourceDefinition->HarvestData.HarvestedItem)) return false;
    
    const int64 Count = static_cast<int64>(ResourceDefinition->HarvestData.HarvestAmount)
        * HarvestMultiplier;
    
    if (Count <= 0 || Count > MAX_int32) return false;
    if (bVineProtected)
    {
        UWorld* World = GetWorld();
        UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
        UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
        const FCPResourceNodeState* State = StateSubsystem ? StateSubsystem->FindState(NodeKey) : nullptr;
        
        if (!State || !State->bVineCleared) return false;
    }
    
    return true;
}

void UCPHarvestComponent::BeginTimeInteraction(AActor* Interactor)
{
    Super::BeginTimeInteraction(Interactor);
    
    if (!IsValid(Interactor) || !CanInteract(Interactor)) return;
    
    PlayHarvestPresentation(Interactor);
}

void UCPHarvestComponent::StopHarvestPresentation(AActor* Interactor)
{
    USkeletalMeshComponent* Mesh = IsValid(Interactor)
        ? Interactor->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    
    if (Anim && HarvestMontage && Anim->Montage_IsPlaying(HarvestMontage))
        Anim->Montage_Stop(0.1f, HarvestMontage);
}

void UCPHarvestComponent::PlayHarvestPresentation(AActor* Interactor)
{
    if (!IsValid(Interactor) || !IsValid(GetOwner())) return;
    
    if (IsValid(HarvestSound))
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), HarvestSound, GetOwner()->GetActorLocation());
    
    USkeletalMeshComponent* Mesh = Interactor->FindComponentByClass<USkeletalMeshComponent>();
    UAnimInstance* Anim = Mesh ? Mesh->GetAnimInstance() : nullptr;
    
    if (Anim && HarvestMontage) Anim->Montage_Play(HarvestMontage);
}

FVector UCPHarvestComponent::FindToolImpactPoint(const FVector& From, const FVector& Outside) const
{
    const AActor* Owner = GetOwner();
    if (!IsValid(Owner)) return From;
    
    FVector Best = Owner->GetActorLocation();
    float BestDistSq = BIG_NUMBER;
    
    TInlineComponentArray<UPrimitiveComponent*> Primitives(Owner);
    for (UPrimitiveComponent* Primitive : Primitives)
    {
        if (!IsValid(Primitive) || !Primitive->IsCollisionEnabled()) continue;
        
        FVector Point;
        // 음수: 물리 바디 없음, 0: From이 충돌 내부(이때 Point는 From 그대로)
        const float Distance = Primitive->GetClosestPointOnCollision(From, Point);
        if (Distance < 0.f) continue;
        
        if (Distance <= KINDA_SMALL_NUMBER)
        {
            // 도구 중심이 채집물 안에 들어간 경우: 바깥에서 안으로 선을 그어 겉면을 찾는다
            FHitResult Hit;
            if (Primitive->LineTraceComponent(Hit, Outside, From, FCollisionQueryParams::DefaultQueryParam))
                Point = Hit.ImpactPoint;
        }
        
        const float DistSq = FVector::DistSquared(From, Point);
        if (DistSq < BestDistSq)
        {
            BestDistSq = DistSq;
            Best = Point;
        }
    }
    
    return Best;
}

void UCPHarvestComponent::PlayToolPresentation(const UCPResourceDefinition* Definition, const FVector& ImpactPoint,
    const FVector& FaceToward, bool bBroken) const
{
    UWorld* World = GetWorld();
    if (!World || !IsValid(Definition)) return;
    
    UNiagaraSystem* FX = bBroken && Definition->ToolBreakFX ? Definition->ToolBreakFX : Definition->ToolHitFX;
    USoundBase* Sound = bBroken && Definition->ToolBreakSound ? Definition->ToolBreakSound : Definition->ToolHitSound;
    
    // 이펙트 X축이 표면에서 플레이어 쪽(바깥)을 향하게 한다
    const FVector Outward = (FaceToward - ImpactPoint).GetSafeNormal();
    const FRotator Facing = Outward.IsNearlyZero() ? FRotator::ZeroRotator : Outward.Rotation();
    
    if (FX)
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, FX, ImpactPoint, Facing,
            FVector::OneVector, true, true, ENCPoolMethod::AutoRelease);
    
    if (Sound) UGameplayStatics::PlaySoundAtLocation(World, Sound, ImpactPoint);
}

bool UCPHarvestComponent::TryInteract(AActor* Interactor)
{
    if (!IsValid(Interactor) || !CanInteract(Interactor) || !Super::TryInteract(Interactor)) return false;
    if (IsToolResource()){
        UCPToolHarvestComponent* Tool = Interactor->FindComponentByClass<UCPToolHarvestComponent>();
        return Tool && Tool->BeginToolInteraction(this);
    }
    return CommitHarvest(Interactor);
}

bool UCPHarvestComponent::CommitHarvest(AActor* Interactor)
{
    if (!IsValid(Interactor) || !CanHarvest()) return false;
    UWorld* World = GetWorld();
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    UCPInventoryComponent* Inventory = Interactor->FindComponentByClass<UCPInventoryComponent>();
    UCPResourceStateSubsystem* State = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
    UCPTimeSubsystem* Time = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
    UCPObjectPoolSubsystem* Pool = World ? World->GetSubsystem<UCPObjectPoolSubsystem>() : nullptr;
    
    if (!Inventory || !State || !Time || !Pool || !IsValid(GetOwner())) return false;

    TGuardValue<bool> CommitGuard(bCommitInProgress, true);
    UCPForageableItemData* Item = ResourceDefinition->HarvestData.HarvestedItem;
    const int32 Count = static_cast<int32>(static_cast<int64>(ResourceDefinition->HarvestData.HarvestAmount)
        * HarvestMultiplier);
    const FCPResourceNodeKey SavedKey = NodeKey;
    const float SavedRespawn = ResourceDefinition->RespawnDuration;
    const uint32 SavedRevision = ResourceRevision;
    const bool bPlayOnSuccess = UseInteractionSession();
    
    if (!FMath::IsFinite(SavedRespawn) || SavedRespawn < 0.f) return false;

    FCPItemInstance HarvestedInstance;
    HarvestedInstance.SourceItemData = Item;

    // 한 번만 얻는 아이템은 가방에 자리가 있을 때만 채집한다. 넘친 수량이 바닥에 떨어져 사라지지 않게 한다.
    const bool bOneTimeItem = Item->bOneTimeItem;
    if (bOneTimeItem && !Inventory->CanStoreItem(HarvestedInstance)) return false;

    bHarvestCommitted = true;

    const int32 Leftover = Inventory->TryGetItemFromInstance(HarvestedInstance, Count);
    
    if (Leftover > 0){
        const TSubclassOf<ACPThrowablePropBase> PropClass = Item->AlchemyPropClass.LoadSynchronous();
        const FVector BaseLocation = Interactor->GetActorLocation() + Interactor->GetActorForwardVector() * 100.f;
        
        for (int32 i = 0; i < Leftover; ++i){
            const FVector SpawnLocation = BaseLocation + 
                FVector(FMath::RandRange(-50.f, 50.f), FMath::RandRange(-50.f, 50.f), 10.f);
            
            ACPThrowablePropBase* DroppedProp = World->SpawnActor<ACPThrowablePropBase>(PropClass, SpawnLocation, FRotator::ZeroRotator);
            if (!DroppedProp) continue;
            DroppedProp->InitializeFromItemData(Item, HarvestedInstance.CurrentEffects);
        }
    }
    
    // 한 번만 얻는 아이템은 이 자리를 영구 완료로 남겨 스포너가 다시 만들지 않게 한다.
    if (bOneTimeItem) State->MarkPermanentlyDone(SavedKey);

    State->MarkHarvested(SavedKey, SavedRespawn);

    if (UCPCodexSubsystem* Codex = GI->GetSubsystem<UCPCodexSubsystem>())
        Codex->RecordForageableEntry(Item);
    
    if (IsValid(this) && ResourceRevision == SavedRevision && IsValid(GetOwner()))
    {
        if (bPlayOnSuccess) PlayHarvestPresentation(Interactor);
        Pool->ReleaseActor(GetOwner());
    }
    
    return true;
}

const UCPHarvestProfile* UCPHarvestComponent::GetHarvestProfile() const
{
    return RuntimeHarvestProfile.Get();
}
bool UCPHarvestComponent::UseInteractionSession() const
{
    return !IsToolResource() && IsValid(GetHarvestProfile());
}
UCPInteractionSession* UCPHarvestComponent::CreateInteractionSession(UObject* SessionOwner,
    AActor* Interactor)
{
    const UCPHarvestProfile* Profile = GetHarvestProfile();
    
    if (!IsValid(SessionOwner) || !IsValid(Interactor) || !CanInteract(Interactor) || !Profile) return nullptr;
    
    FString Error;
    
    if (!Profile->IsValidProfile(Error))
    {
        UE_LOG(LogTemp, Error, TEXT("Invalid harvest profile %s: %s"), *GetNameSafe(Profile), *Error);
        return nullptr;
    }
    
    switch (Profile->Method)
    {
    case ECPHarvestMethod::Timing:
    {
        auto* Session = NewObject<UCPHarvestTimingSession>(SessionOwner);
        Session->Initialize(Profile->Timing);
            
        return Session;
    }
        
    case ECPHarvestMethod::Sequence:
    {
        auto* Session = NewObject<UCPHarvestSequenceSession>(SessionOwner);
        Session->Initialize(Profile->Sequence);
            
        return Session;
    }
        
    case ECPHarvestMethod::Sustain:
    {
        auto* Session = NewObject<UCPHarvestSustainSession>(SessionOwner);
        Session->Initialize(Profile->Sustain);
            
        return Session;
    }
    }
    
    return nullptr;
}
bool UCPHarvestComponent::IsToolResource() const
{
    return IsValid(ResourceDefinition) && ResourceDefinition->HarvestRoute == ECPResourceHarvestRoute::Tool;
}

float UCPHarvestComponent::GetResourceMaxHealth() const
{
    if (!IsValid(ResourceDefinition)) return 0.f;
    
    const float Health = ResourceDefinition->ResourceMaxHealth;
    return FMath::IsFinite(Health) && Health > 0.f ? Health : 0.f;
}

float UCPHarvestComponent::CalculateToolDamage(ECPHarvestTool Tool, int32 ToolLevel, float BaseDamage) const
{
    if (!IsValid(ResourceDefinition) || !FMath::IsFinite(BaseDamage) || BaseDamage <= 0.f) return 0.f;
    
    // 다른 도구를 쓸 때 데미지 감소가 필요하다면 여기를 바꿀 것.
    if (Tool == ECPHarvestTool::None || Tool != ResourceDefinition->RequiredTool) return 0.f;

    // 요구 레벨에 못 미치면 채집할 수 없다
    return ToolLevel >= ResourceDefinition->RequiredToolLevel ? BaseDamage : 0.f;
}

void UCPHarvestComponent::UpdateToolPrompt()
{
    if (!IsToolResource()) return;
    const TCHAR* ToolName = ResourceDefinition->RequiredTool == ECPHarvestTool::Axe ? TEXT("도끼")
        : ResourceDefinition->RequiredTool == ECPHarvestTool::Pickaxe ? TEXT("곡괭이")
        : ResourceDefinition->RequiredTool == ECPHarvestTool::Hoe ? TEXT("호미") : TEXT("설정 오류");
    InteractionPrompt = FText::FromString(FString::Printf(TEXT(" %s Lv.%d 필요\n %.0f / %.0f"),
        ToolName, ResourceDefinition->RequiredToolLevel, CurrentResourceHealth, GetResourceMaxHealth()));
}

bool UCPHarvestComponent::CanReceiveToolHit(ECPHarvestTool Tool, int32 ToolLevel, float BaseDamage) const
{
    return IsToolResource() && CanHarvest()
        && FMath::IsFinite(CurrentResourceHealth) && CurrentResourceHealth > 0.f
        && CalculateToolDamage(Tool, ToolLevel, BaseDamage) > 0.f;
}

bool UCPHarvestComponent::ApplyToolHit(AActor* Interactor, ECPHarvestTool Tool, int32 ToolLevel,
    float BaseDamage, const FVector& ImpactFrom)
{
    if (!IsValid(Interactor) || !CanReceiveToolHit(Tool, ToolLevel, BaseDamage)) return false;
    
    const float Damage = CalculateToolDamage(Tool, ToolLevel, BaseDamage);
    if (Damage <= 0.f) return false;
    
    // 채집 확정 시 노드가 풀로 반환되며 정의가 비워지므로 연출에 쓸 값을 먼저 보관한다
    const UCPResourceDefinition* Definition = ResourceDefinition;
    
    // 플레이어 위치를 도구 높이로 옮긴 점. 채집물 바깥 기준점이자 이펙트가 향할 곳이다
    const FVector InteractorLocation = Interactor->GetActorLocation();
    const FVector Outside(InteractorLocation.X, InteractorLocation.Y, ImpactFrom.Z);
    const FVector ImpactPoint = FindToolImpactPoint(ImpactFrom, Outside);
    
    const float Previous = CurrentResourceHealth;
    const uint32 Revision = ResourceRevision;
    CurrentResourceHealth = FMath::Max(0.f, Previous - Damage);
    
    if (CurrentResourceHealth > 0.f)
    {
        UpdateToolPrompt();
        RefreshUI();
        PlayToolPresentation(Definition, ImpactPoint, Outside, false);
        
        return true;
    }
    
    if (CommitHarvest(Interactor))
    {
        PlayToolPresentation(Definition, ImpactPoint, Outside, true);
        return true;
    }
    
    if (ResourceRevision == Revision && !bHarvestCommitted)
    {
        CurrentResourceHealth = Previous;
        UpdateToolPrompt();
        RefreshUI();
    }
    
    return false;
}
