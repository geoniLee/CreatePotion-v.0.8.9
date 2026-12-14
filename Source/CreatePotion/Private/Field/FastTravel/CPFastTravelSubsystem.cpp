// CPFastTravelSubsystem.cpp

#include "Field/FastTravel/CPFastTravelSubsystem.h"

#include "Components/CapsuleComponent.h"
#include "Data/CPFastTravelAreaData.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameInstance/Subsystem/CPLevelTravelSubsystem.h"

bool UCPFastTravelSubsystem::TravelTo(const FVector& Location, float Yaw, APawn* Pawn)
{
	if (!IsValid(Pawn)) return false;

	// CPRespawnComponent와 동일하게 이동 전후 이동량/힘 제거
	ACharacter* Character = Cast<ACharacter>(Pawn);
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (Movement)
	{
		Movement->StopMovementImmediately();
		Movement->ClearAccumulatedForces();
	}

	// 지면 위 + 캡슐 높이만큼 올려서 바닥에 끼지 않도록
	FVector ArrivalLocation = FindGroundLocation(Location, Pawn);
	if (Character && Character->GetCapsuleComponent())
	{
		ArrivalLocation.Z += Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	const FRotator Rotation(0.f, Yaw, 0.f);
	if (!Pawn->TeleportTo(ArrivalLocation, Rotation, false, false)) return false;

	if (Movement)
	{
		Movement->StopMovementImmediately();
		Movement->ClearAccumulatedForces();
	}
	Pawn->ConsumeMovementInputVector();

	if (AController* Controller = Pawn->GetController())
	{
		Controller->SetControlRotation(Rotation);
	}
	return true;
}

bool UCPFastTravelSubsystem::TravelToAreaLevel(const FCPFastTravelArea& Area)
{
	UCPLevelTravelSubsystem* LevelTravel = GetGameInstance()->GetSubsystem<UCPLevelTravelSubsystem>();
	if (!LevelTravel || Area.Level.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("[FastTravel] %s 지역의 레벨이 기록되지 않았습니다."), *Area.AreaId.ToString());
		return false;
	}

	// 레벨의 Default 시작 지점에 스폰된 뒤 CPFastTravelMapComponent가 기둥 앞으로 옮긴다
	PendingArrivalAreaId = Area.AreaId;
	LevelTravel->TravelToLevel(Area.Level, NAME_None);
	return true;
}

FName UCPFastTravelSubsystem::ConsumePendingArrivalAreaId()
{
	const FName AreaId = PendingArrivalAreaId;
	PendingArrivalAreaId = NAME_None;
	return AreaId;
}

bool UCPFastTravelSubsystem::UnlockArea(FName AreaId, const FText& DisplayName)
{
	if (AreaId.IsNone() || UnlockedAreaIds.Contains(AreaId)) return false;

	UnlockedAreaIds.Add(AreaId);
	OnAreaUnlocked.Broadcast(AreaId, DisplayName);
	return true;
}

bool UCPFastTravelSubsystem::IsAreaUnlocked(FName AreaId) const
{
	return UnlockedAreaIds.Contains(AreaId);
}

FCPFastTravelSaveData UCPFastTravelSubsystem::GetSaveData() const
{
	FCPFastTravelSaveData SaveData;
	SaveData.UnlockedAreaIds = UnlockedAreaIds.Array();
	return SaveData;
}

void UCPFastTravelSubsystem::LoadSaveData(const FCPFastTravelSaveData& SaveData)
{
	UnlockedAreaIds = TSet<FName>(SaveData.UnlockedAreaIds);
}

void UCPFastTravelSubsystem::ResetData()
{
	UnlockedAreaIds.Reset();
	PendingArrivalAreaId = NAME_None;
}

FVector UCPFastTravelSubsystem::FindGroundLocation(const FVector& Location, const APawn* Pawn) const
{
	UWorld* World = Pawn ? Pawn->GetWorld() : nullptr;
	if (!World) return Location;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CPFastTravelGround), false, Pawn);
	const FVector End = Location - FVector(0.f, 0.f, GroundTraceHalfHeight);

	// 1차: 입력한 Z 살짝 위에서 아래로 (지붕/나무 위에 서지 않도록)
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Location + FVector(0.f, 0.f, GroundTraceStartOffset), End, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}

	// 2차: Z를 대충 입력한 경우 높은 곳에서 다시 탐색
	if (World->LineTraceSingleByChannel(Hit, Location + FVector(0.f, 0.f, GroundTraceHalfHeight), End, ECC_Visibility, Params))
	{
		return Hit.ImpactPoint;
	}
	return Location;
}
