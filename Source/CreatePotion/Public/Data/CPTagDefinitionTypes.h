// CPTagDefinitionTypes.h

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "CPTagDefinitionTypes.generated.h"

USTRUCT(BlueprintType)
struct FCPTagCombinationEntry
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	FGameplayTag OtherTag;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	FGameplayTag ResultTag;
};

USTRUCT(BlueprintType)
struct FCPTagDefinitionRow : public FTableRowBase
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	FGameplayTag Tag;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	FText DisplayName;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	TArray<FCPTagCombinationEntry> Combinations;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor LiquidColor01 = FLinearColor::White;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor LiquidColor02 = FLinearColor::White;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor SurfaceColor01 = FLinearColor::White;
};

class CREATEPOTION_API FCPTagDefinitionLookup
{
public:
	static const FCPTagDefinitionRow* FindRow(const UDataTable* Table, const FGameplayTag& Tag);

	static FText GetDisplayName(const FGameplayTag& Tag);
};
