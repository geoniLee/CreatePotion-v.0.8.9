#include "Field/Actor/CPResourceProtectorActor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Resource/System/CPObjectPoolSubsystem.h"
#include "Resource/System/CPResourceStateSubsystem.h"

ACPResourceProtectorActor::ACPResourceProtectorActor()
{
	PotionArea = CreateDefaultSubobject<USphereComponent>(TEXT("PotionArea"));
	PotionArea->SetupAttachment(Root);
	PotionArea->SetSphereRadius(80.f);

	// 포션은 오브젝트 종류로 대상을 찾으므로 응답을 모두 무시해도 범위 검사에는 잡힌다.
	PotionArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PotionArea->SetCollisionObjectType(ECC_WorldDynamic);
	PotionArea->SetCollisionResponseToAllChannels(ECR_Ignore);
	PotionArea->SetGenerateOverlapEvents(false);
	PotionArea->SetCanEverAffectNavigation(false);
}

void ACPResourceProtectorActor::InitializeProtector(const FCPResourceNodeKey& InNodeKey, AActor* InProtectedNode)
{
	NodeKey = InNodeKey;
	ProtectedNode = InProtectedNode;

	ApplyNodeMaterial(true);
}

bool ACPResourceProtectorActor::ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor)
{
	if (!HasAuthority() || !NodeKey.IsValid())
	{
		return false;
	}

	if (!UnlockTags.HasTagExact(EventTag))
	{
		return false;
	}

	UGameInstance* GI = GetGameInstance();
	UCPResourceStateSubsystem* StateSubsystem = GI ? GI->GetSubsystem<UCPResourceStateSubsystem>() : nullptr;
	if (!StateSubsystem) return false;

	// 덩굴 보호와 같은 기록을 쓴다. 채집 컴포넌트가 이 기록을 보고 채집을 허용한다.
	StateSubsystem->MarkVineCleared(NodeKey);

	PlayStartSound();
	OnProtectorUnlocked();
	ReturnToPool();

	return true;
}

void ACPResourceProtectorActor::OnAcquireFromPool_Implementation()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

void ACPResourceProtectorActor::OnReleaseToPool_Implementation()
{
	ApplyNodeMaterial(false);

	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);

	NodeKey = FCPResourceNodeKey();
	ProtectedNode = nullptr;
}

void ACPResourceProtectorActor::ApplyNodeMaterial(bool bProtecting)
{
	if (!ProtectedNodeMaterial) return;

	AActor* Node = ProtectedNode.Get();
	if (!Node) return;

	UStaticMeshComponent* NodeMesh = Cast<UStaticMeshComponent>(Node->GetRootComponent());
	if (!NodeMesh) return;

	for (int32 MaterialIndex = 0; MaterialIndex < NodeMesh->GetNumMaterials(); ++MaterialIndex)
	{
		// nullptr을 넣으면 덮어쓴 머티리얼이 지워져 메시의 원래 머티리얼로 돌아간다.
		NodeMesh->SetMaterial(MaterialIndex, bProtecting ? ProtectedNodeMaterial.Get() : nullptr);
	}
}

void ACPResourceProtectorActor::ReturnToPool()
{
	UWorld* World = GetWorld();
	UCPObjectPoolSubsystem* Pool = World ? World->GetSubsystem<UCPObjectPoolSubsystem>() : nullptr;
	if (!Pool) return;

	Pool->ReleaseActor(this);
}
