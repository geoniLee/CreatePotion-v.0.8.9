// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CPDTSettings.generated.h"

class UDataTable;
class UCPFastTravelAreaData;
/**
 * 
 */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="CreatePotion Data Table Settings"))
class CREATEPOTION_API UCPDTSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Tag")
	TSoftObjectPtr<UDataTable> TagDefinitionTable;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Quest")
	TSoftObjectPtr<UDataTable> QuestScriptTable;
	
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Quest")
	TSoftObjectPtr<UDataTable> QuestAnswerTable;
	
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Quest")
	TSoftObjectPtr<UDataTable> RandomQuestAnswerTable;

	// 빠른 이동 지역 목록 (맵 위젯, 기둥, 맵 마커가 함께 사용)
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "FastTravel")
	TSoftObjectPtr<UCPFastTravelAreaData> FastTravelAreaData;
};
