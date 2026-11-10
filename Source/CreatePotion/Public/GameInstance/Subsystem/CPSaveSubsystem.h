#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CPSaveSubsystem.generated.h"

// 세이브 / 로드 담당 서브시스템
UCLASS()
class CREATEPOTION_API UCPSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveGame(int32 SlotIndex);
	
	UFUNCTION(BlueprintCallable, Category = "Save")	
	UCPSaveGame* LoadGame(int32 SlotIndex);
	
	UFUNCTION(BlueprintCallable, Category = "Save")
	void ResetGameSession();
	
	void ApplyLoadPlayerTransform(APawn* InPawn);
	
	// 자동 저장
	UFUNCTION(BlueprintCallable, Category = "Save")
	void StartAutoSave(float IntervalSeconds);
	
	UFUNCTION(BlueprintCallable, Category = "Save")
	void StopAutoSave();
	
protected:
	virtual void Deinitialize() override;
	
private:
	FTimerHandle AutoSaveTimerHandle;
	
	bool bHasLoadedTransform = false;
	
	FVector LoadedLocation = FVector::ZeroVector;
	
	FRotator LoadedRotation = FRotator::ZeroRotator;
};
