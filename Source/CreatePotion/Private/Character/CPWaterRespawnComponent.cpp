// CPWaterRespawnComponent.cpp

#include "Character/CPWaterRespawnComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Character/CPHealthComponent.h"
#include "Character/CPInteractionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "LandscapeProxy.h"
#include "TimerManager.h"

UCPWaterRespawnComponent::UCPWaterRespawnComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCPWaterRespawnComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!IsValid(OwnerCharacter)) return;

	HealthComponent = OwnerCharacter->FindComponentByClass<UCPHealthComponent>();
	InteractionComponent = OwnerCharacter->FindComponentByClass<UCPInteractionComponent>();

	if (UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent())
	{
		Capsule->OnComponentBeginOverlap.AddUniqueDynamic(this, &UCPWaterRespawnComponent::HandleCapsuleBeginOverlap);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			GroundRecordTimerHandle, this, &UCPWaterRespawnComponent::RecordGroundLocation,
			FMath::Max(GroundRecordInterval, 0.05f), true);
	}

	// 물속에서 시작한 경우를 위해 한 번 검사한다. 물 밖이면 첫 검사에서 꺼진다.
	StartDepthCheck();
}

void UCPWaterRespawnComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DepthCheckTimerHandle);
		World->GetTimerManager().ClearTimer(ReturnTimerHandle);
		World->GetTimerManager().ClearTimer(GroundRecordTimerHandle);
	}

	if (IsValid(OwnerCharacter))
	{
		if (UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent())
		{
			Capsule->OnComponentBeginOverlap.RemoveDynamic(this, &UCPWaterRespawnComponent::HandleCapsuleBeginOverlap);
		}
	}

	if (bReturning)
	{
		if (APlayerCameraManager* CameraManager = GetCameraManager())
		{
			CameraManager->StopCameraFade();
		}
	}

	ReleaseLocks();
	bReturning = false;
	PendingReturnPoint.Reset();

	Super::EndPlay(EndPlayReason);
}

void UCPWaterRespawnComponent::HandleCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!IsWaterComponent(OtherComp)) return;

	StartDepthCheck();
}

void UCPWaterRespawnComponent::StartDepthCheck()
{
	UWorld* World = GetWorld();
	if (!World || bReturning) return;
	if (World->GetTimerManager().IsTimerActive(DepthCheckTimerHandle)) return;

	World->GetTimerManager().SetTimer(
		DepthCheckTimerHandle, this, &UCPWaterRespawnComponent::CheckWaterDepth,
		FMath::Max(DepthCheckInterval, 0.02f), true);
}

void UCPWaterRespawnComponent::CheckWaterDepth()
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(OwnerCharacter) || bReturning) return;

	const float Depth = GetSubmergedDepth();

	// 겹친 물이 없으면 물에서 나온 것
	if (Depth < 0.f)
	{
		World->GetTimerManager().ClearTimer(DepthCheckTimerHandle);
		return;
	}

	if (Depth < SubmergedDepthToReturn) return;

	// 사망 중에는 사망 부활(UCPRespawnComponent)에 맡긴다
	if (IsValid(HealthComponent) && HealthComponent->IsDead()) return;

	// 마지막으로 서 있던 물 밖 지면 기준으로 고른다(강 중앙에 떨어져도 출발한 둑으로)
	const FVector SearchOrigin = bHasLastGroundLocation ? LastGroundLocation : OwnerCharacter->GetActorLocation();
	AActor* ReturnPoint = FindNearestReturnPoint(SearchOrigin);
	if (!ReturnPoint)
	{
		if (!bWarnedNoReturnPoint)
		{
			UE_LOG(LogTemp, Warning, TEXT("[WaterRespawn] 태그 %s 인 복귀 지점이 레벨에 없습니다."), *ReturnPointTag.ToString());
			bWarnedNoReturnPoint = true;
		}
		return;
	}

	BeginReturn(ReturnPoint);
}

float UCPWaterRespawnComponent::GetSubmergedDepth() const
{
	const UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent();
	if (!Capsule) return -1.f;

	const FVector Center = Capsule->GetComponentLocation();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float BottomZ = Center.Z - HalfHeight;

	// 물 충돌체에만 위에서 아래로 선을 그어 수면을 찾는다
	const FVector TraceStart(Center.X, Center.Y, Center.Z + HalfHeight + SurfaceSearchHeight);
	const FVector TraceEnd(Center.X, Center.Y, BottomZ);
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(CPWaterRespawnSurface), false);

	TArray<UPrimitiveComponent*> OverlappingComponents;
	Capsule->GetOverlappingComponents(OverlappingComponents);

	float DeepestDepth = -1.f;
	for (UPrimitiveComponent* Component : OverlappingComponents)
	{
		if (!IsWaterComponent(Component)) continue;

		FHitResult Hit;
		if (Component->LineTraceComponent(Hit, TraceStart, TraceEnd, QueryParams))
		{
			DeepestDepth = FMath::Max(DeepestDepth, Hit.ImpactPoint.Z - BottomZ);
		}
		else
		{
			// 겹쳤지만 수면을 못 찾으면 얕은 물로 본다
			DeepestDepth = FMath::Max(DeepestDepth, 0.f);
		}
	}

	return DeepestDepth;
}

bool UCPWaterRespawnComponent::IsWaterComponent(const UPrimitiveComponent* Component)
{
	// Water 플러그인이 강·호수·바다의 충돌에 쓰는 프로필 이름(Config/DefaultEngine.ini)
	static const FName WaterCollisionProfileName(TEXT("WaterBodyCollision"));
	return IsValid(Component) && Component->GetCollisionProfileName() == WaterCollisionProfileName;
}

AActor* UCPWaterRespawnComponent::FindNearestReturnPoint(const FVector& FromLocation) const
{
	UWorld* World = GetWorld();
	if (!World || ReturnPointTag.IsNone()) return nullptr;

	AActor* Nearest = nullptr;
	double NearestDistSq = TNumericLimits<double>::Max();

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Candidate = *It;
		if (!IsValid(Candidate) || !Candidate->ActorHasTag(ReturnPointTag)) continue;

		const double DistSq = FVector::DistSquared2D(FromLocation, Candidate->GetActorLocation());
		if (DistSq < NearestDistSq)
		{
			NearestDistSq = DistSq;
			Nearest = Candidate;
		}
	}

	return Nearest;
}

void UCPWaterRespawnComponent::BeginReturn(AActor* ReturnPoint)
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(OwnerCharacter)) return;

	bReturning = true;
	PendingReturnPoint = ReturnPoint;
	World->GetTimerManager().ClearTimer(DepthCheckTimerHandle);

	if (AController* Controller = OwnerCharacter->GetController())
	{
		if (!bMoveInputLocked)
		{
			Controller->SetIgnoreMoveInput(true);
			bMoveInputLocked = true;
		}
	}

	if (IsValid(InteractionComponent) && !bInteractionBlocked)
	{
		InteractionComponent->AddInteractionBlock(this);
		bInteractionBlocked = true;
	}

	APlayerCameraManager* CameraManager = GetCameraManager();
	if (!CameraManager || FadeOutDuration <= 0.f)
	{
		HandleFadeOutFinished();
		return;
	}

	// 다 어두워진 뒤에도 검은 화면을 유지한다(bHoldWhenFinished = true)
	CameraManager->StartCameraFade(0.f, 1.f, FadeOutDuration, FLinearColor::Black, false, true);
	World->GetTimerManager().SetTimer(
		ReturnTimerHandle, this, &UCPWaterRespawnComponent::HandleFadeOutFinished, FadeOutDuration, false);
}

void UCPWaterRespawnComponent::HandleFadeOutFinished()
{
	UWorld* World = GetWorld();
	if (!World) return;

	const AActor* ReturnPoint = PendingReturnPoint.Get();
	PendingReturnPoint.Reset();

	const bool bDead = IsValid(HealthComponent) && HealthComponent->IsDead();
	if (IsValid(ReturnPoint) && !bDead)
	{
		TeleportToReturnPoint(ReturnPoint);
	}

	if (BlackHoldDuration <= 0.f)
	{
		StartFadeIn();
		return;
	}

	World->GetTimerManager().SetTimer(
		ReturnTimerHandle, this, &UCPWaterRespawnComponent::StartFadeIn, BlackHoldDuration, false);
}

void UCPWaterRespawnComponent::StartFadeIn()
{
	UWorld* World = GetWorld();
	if (!World) return;

	// 밝아지기 시작할 때부터 움직일 수 있게 한다
	ReleaseLocks();

	APlayerCameraManager* CameraManager = GetCameraManager();
	if (!CameraManager || FadeInDuration <= 0.f)
	{
		if (CameraManager) CameraManager->StopCameraFade();
		FinishReturn();
		return;
	}

	CameraManager->StartCameraFade(1.f, 0.f, FadeInDuration, FLinearColor::Black, false, false);
	World->GetTimerManager().SetTimer(
		ReturnTimerHandle, this, &UCPWaterRespawnComponent::FinishReturn, FadeInDuration, false);
}

void UCPWaterRespawnComponent::FinishReturn()
{
	bReturning = false;

	// 복귀 지점이 물속에 잘못 놓인 경우에도 다시 잡히도록 한 번 검사한다
	StartDepthCheck();
}

void UCPWaterRespawnComponent::TeleportToReturnPoint(const AActor* ReturnPoint)
{
	if (!IsValid(OwnerCharacter) || !IsValid(ReturnPoint)) return;

	UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();
	const UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent();
	const float HalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.f;

	// TargetPoint는 바닥에 놓으므로 캡슐 중심 높이만큼 올린다
	const FVector Location = ReturnPoint->GetActorLocation() + FVector(0.f, 0.f, HalfHeight + ReturnHeightOffset);
	// 방향 유지면 지금 몸 방향 그대로, 아니면 지점의 방향
	const float Yaw = bResetControlRotation ? ReturnPoint->GetActorRotation().Yaw : OwnerCharacter->GetActorRotation().Yaw;
	const FRotator Rotation(0.f, Yaw, 0.f);

	if (Movement)
	{
		Movement->StopMovementImmediately();
		Movement->ClearAccumulatedForces();
	}

	if (!OwnerCharacter->TeleportTo(Location, Rotation, false, false))
	{
		UE_LOG(LogTemp, Warning, TEXT("[WaterRespawn] %s 로 이동하지 못했습니다. 지점이 막혀 있는지 확인하세요."), *ReturnPoint->GetName());
		return;
	}

	if (Movement)
	{
		Movement->StopMovementImmediately();
		Movement->ClearAccumulatedForces();
	}

	OwnerCharacter->ConsumeMovementInputVector();

	LastGroundLocation = Location;
	bHasLastGroundLocation = true;

	if (bResetControlRotation)
	{
		if (AController* Controller = OwnerCharacter->GetController())
		{
			Controller->SetControlRotation(Rotation);
		}
	}
}

void UCPWaterRespawnComponent::RecordGroundLocation()
{
	if (!IsValid(OwnerCharacter) || bReturning) return;

	const UCharacterMovementComponent* Movement = OwnerCharacter->GetCharacterMovement();
	if (!Movement || !Movement->IsMovingOnGround()) return;

	// 지형 위에서만 기록한다. 기둥·얼음 발판·움직이는 발판처럼 물 위의 건너기 수단에서 떨어져 건너편으로 넘어가는 것을 막는다
	const AActor* FloorActor = Movement->CurrentFloor.HitResult.GetActor();
	if (!IsValid(FloorActor) || !FloorActor->IsA<ALandscapeProxy>()) return;

	// 물과 겹친 동안(강바닥·얕은 물)은 기록하지 않는다
	if (GetSubmergedDepth() >= 0.f) return;

	LastGroundLocation = OwnerCharacter->GetActorLocation();
	bHasLastGroundLocation = true;
}

void UCPWaterRespawnComponent::ReleaseLocks()
{
	if (bMoveInputLocked)
	{
		if (IsValid(OwnerCharacter))
		{
			if (AController* Controller = OwnerCharacter->GetController())
			{
				Controller->SetIgnoreMoveInput(false);
			}
		}
		bMoveInputLocked = false;
	}

	if (bInteractionBlocked)
	{
		if (IsValid(InteractionComponent))
		{
			InteractionComponent->RemoveInteractionBlock(this);
		}
		bInteractionBlocked = false;
	}
}

APlayerCameraManager* UCPWaterRespawnComponent::GetCameraManager() const
{
	if (!IsValid(OwnerCharacter)) return nullptr;

	const APlayerController* PlayerController = Cast<APlayerController>(OwnerCharacter->GetController());
	return PlayerController ? PlayerController->PlayerCameraManager : nullptr;
}
