// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CPToolDefinition.generated.h"

class UCPForageableItemData;

USTRUCT(BlueprintType)
struct FCPToolHarvestLevel
{
	GENERATED_BODY()
	
	// 손에 드는 메시
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMesh> Mesh;
	
	// 타격당 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
	float Damage = 25.f;
	
	// 도구 칸과 팝업에 표시할 아이콘
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Icon;
	
	// 도구 칸과 팝업에 표시할 이름
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText DisplayName;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(MultiLine="true"))
	FText Description;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Upgrade")
	int32 UpgradeGold = 0;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Upgrade")
	TObjectPtr<UCPForageableItemData> UpgradeItemCost;
	
	// 0이면 재료를 요구하지 않음
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Upgrade")
	int32 UpgradeItemCount = 0;
};

UCLASS()
class CREATEPOTION_API UCPToolDefinition : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tool")
	TArray<FCPToolHarvestLevel> Levels;
};
