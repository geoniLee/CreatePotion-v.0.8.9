#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Interaction/CPInteractionSessionTypes.h"
#include "CPHarvestProfile.generated.h"

USTRUCT(BlueprintType)
struct FCPHarvestTimingSettings
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float CursorSpeed = 1.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0", ClampMax="1"))
    float SuccessMin = 0.4f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0", ClampMax="1"))
    float SuccessMax = 0.6f;
};

USTRUCT(BlueprintType)
struct FCPHarvestSequenceSettings
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1", ClampMax="10"))
    int32 Length = 5;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01", Units="s"))
    float TimeLimit = 5.f;
};

USTRUCT(BlueprintType)
struct FCPHarvestSustainSettings
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float UpwardAcceleration = 2.5f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float Gravity = 1.5f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float MaxSpeed = 1.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float RequiredHoldTime = 2.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0", ClampMax="1"))
    float ZoneCenter = 0.5f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01", ClampMax="0.5"))
    float ZoneHalfSize = 0.15f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0", ClampMax="0.5"))
    float ZoneMoveAmplitude = 0.2f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float ZonePeriod = 3.f;
};

UCLASS()
class CREATEPOTION_API UCPHarvestProfile : public UDataAsset
{
    GENERATED_BODY()
    
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Harvest")
    ECPHarvestMethod Method = ECPHarvestMethod::Timing;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Harvest", meta=(ClampMin="0"))
    float PreparationDuration = 1.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Harvest",
        meta=(EditCondition="Method == ECPHarvestMethod::Timing", EditConditionHides))
    FCPHarvestTimingSettings Timing;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Harvest",
        meta=(EditCondition="Method == ECPHarvestMethod::Sequence", EditConditionHides))
    FCPHarvestSequenceSettings Sequence;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Harvest",
        meta=(EditCondition="Method == ECPHarvestMethod::Sustain", EditConditionHides))
    FCPHarvestSustainSettings Sustain;

    bool IsValidProfile(FString& OutError) const;
};