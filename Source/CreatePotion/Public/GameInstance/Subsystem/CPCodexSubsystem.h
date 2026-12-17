// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Types/CPItemInstanceTypes.h"
#include "CPCodexSubsystem.generated.h"

class UCPNPCDataAsset;
class UCPForageableItemData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnForageableCodexUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNPCCodexUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnForageableCodexRegistered, UCPForageableItemData*, ItemData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnForageableCodexLevelUp, UCPForageableItemData*, ItemData, int32, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNPCCodexRegistered, UCPNPCDataAsset*, NPCData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPotionCodexRegistered, const FCPItemInstance&, Potion);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCodexTagsDiscovered, const TArray<FGameplayTag>&, NewTags);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCodexItemSelected, UCPForageableItemData*, ItemData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCodexNPCSelected, UCPNPCDataAsset*, NPCData);


USTRUCT(BlueprintType)
struct FCPForageableCodexEntry
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex")
	TObjectPtr<UCPForageableItemData> Entry = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex")
	int32 Level = 1;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex")
	int32 HarvestCount = 1;
};

USTRUCT(BlueprintType)
struct FCPNPCCodexEntry
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex")
	TObjectPtr<UCPNPCDataAsset> Entry = nullptr;
};

USTRUCT(BlueprintType)
struct FCPCodexSaveData
{
	GENERATED_BODY()
	
public:
	UPROPERTY()
	TArray<FCPForageableCodexEntry> ForageableEntries;
	
	UPROPERTY()
	TMap<FGameplayTag, bool> DiscoveredTags;

	UPROPERTY()
	TArray<FCPNPCCodexEntry> NPCEntries;

	// 제작해 본 포션 효과 조합 (정렬된 태그 문자열 키)
	UPROPERTY()
	TArray<FString> KnownPotionKeys;
};

UCLASS()
class CREATEPOTION_API UCPCodexSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	// 게임 세이브/로드
	FCPCodexSaveData GetSaveData() const;
	void LoadSaveData(const FCPCodexSaveData& SaveData);
	void ResetData();
	
	// 등록된 전체 채집물 DA를 반환
	UFUNCTION(BlueprintPure, Category = "Codex|Forageable")
	TArray<UCPForageableItemData*> GetRegisteredForageableItems() const;
	
	UFUNCTION(BlueprintPure, Category = "Codex|Tag")
	UCPForageableItemData* FindRegisteredItemByTag(const FGameplayTag& Tag) const;
	
	UFUNCTION(BlueprintCallable, Category = "Codex|Tag")
	bool DiscoverTag(FGameplayTag Tag);
	
	UFUNCTION(BlueprintPure, Category = "Codex|Tag")
	bool IsTagDiscovered(FGameplayTag Tag) const;

	// 포션 효과 조합을 제작 기록에 등록, 처음 제작한 조합이면 true
	bool RecordPotion(const TArray<FGameplayTag>& EffectTags);

	// 제작해 본 적 있는 효과 조합인지 (태그 순서 무관)
	UFUNCTION(BlueprintPure, Category = "Codex|Potion")
	bool IsPotionKnown(const TArray<FGameplayTag>& EffectTags) const;
	
	UFUNCTION(BlueprintCallable, Category = "Codex|Tag")
	TArray<FGameplayTag> DiscoverTags(const TArray<FGameplayTag>& Tags, bool bNotify = true);
	
	// 등록된 채집물이 있는 경우 정보를 반환, 등록 여부만 필요할 경우 ItemData만 인자로 전달
	bool GetForageableEntry(UCPForageableItemData* ItemData, FCPForageableCodexEntry* OutForageableEntry = nullptr) const;
	
	UFUNCTION(BlueprintPure, Category = "Codex|NPC")
	TArray<UCPNPCDataAsset*> GetRegisteredNPCDatas() const;
	
	// 도감 SubSystem에 새로운 채집물을 등록 및 채집 횟수 증가
	UFUNCTION(BlueprintCallable, Category = "Codex|Forageable")
	bool RecordForageableEntry(UCPForageableItemData* ItemData);
	
	UFUNCTION(BlueprintCallable, Category = "Codex|NPC")
	bool RegisterNPCEntry(UCPNPCDataAsset* NPCData);

	// 퀘스트 완료 → 해당 NPC의 새 도장을 애니메이션 대상으로 표시하고 도감을 그 NPC 페이지로 연다
	UFUNCTION(BlueprintCallable, Category = "Codex|NPC")
	void RequestQuestStampReveal(FName QuestID);

	// NPC 페이지에서 호출: 이 NPC에 재생 대기 중인 도장이 있으면 true (호출 시 해제)
	bool ConsumePendingStamp(const UCPNPCDataAsset* NPCData);

	// 퀘스트 완료 시네마틱이 모두 끝나면 미뤄 둔 도장 연출을 이어서 연다
	UFUNCTION()
	void HandleCompletionCinematicsFinished();
	
public:
	UPROPERTY(BlueprintAssignable, Category = "Codex|Forageable")
	FOnForageableCodexUpdated OnForageableCodexUpdated;
	
	UPROPERTY(BlueprintAssignable, Category = "Codex|Forageable")
	FOnCodexItemSelected OnCodexItemSelected;
	
	UPROPERTY(BlueprintAssignable, Category = "Codex|NPC")
	FOnNPCCodexUpdated OnNPCCodexUpdated;
	
	UPROPERTY(BlueprintAssignable, Category = "Codex|NPC")
	FOnCodexNPCSelected OnCodexNPCSelected;

	UPROPERTY(BlueprintAssignable, Category = "Codex|Forageable")
	FOnForageableCodexRegistered OnForageableCodexRegistered;
	
	UPROPERTY(BlueprintAssignable, Category = "Codex|Forageable")
	FOnForageableCodexLevelUp OnForageableCodexLevelUp;
	
	UPROPERTY(BlueprintAssignable, Category = "Codex|Forageable")
	FOnNPCCodexRegistered OnNPCCodexRegistered;

	// 처음 제작한 조합의 포션이 제작 기록에 등록됐을 때
	UPROPERTY(BlueprintAssignable, Category = "Codex|Potion")
	FOnPotionCodexRegistered OnPotionCodexRegistered;
	
	// 새로운 태그가 하나 이상 발견됐을 때
	UPROPERTY(BlueprintAssignable, Category = "Codex|Tag")
	FOnCodexTagsDiscovered OnCodexTagsDiscovered;
	
	bool MarkTagDiscovered(const FGameplayTag& Tag);

	
	
protected:
	UPROPERTY(BlueprintReadOnly, Category = "Codex|Forageable")
	TMap<TObjectPtr<UCPForageableItemData>, FCPForageableCodexEntry> ForageableCodexEntries;
	
	UPROPERTY(BlueprintReadOnly, Category = "Codex|Tag")
	TMap<FGameplayTag, bool> DiscoveredTags;
	
	UPROPERTY(BlueprintReadOnly, Category = "Codex|NPC")
	TMap<TObjectPtr<UCPNPCDataAsset>, FCPNPCCodexEntry> NPCCodexEntries;

	UPROPERTY()
	TSet<FString> KnownPotionKeys;

	// 도장 애니메이션 대기 중인 NPC (저장하지 않음)
	UPROPERTY()
	TObjectPtr<UCPNPCDataAsset> PendingStampNPC;

	// 시네마틱 재생 중이라 열기를 미룬 퀘스트 ID (저장하지 않음)
	FName DeferredStampQuestID;

private:
	inline static constexpr int32 RequiredCount[] = {1, 5, 10, 20};
	static constexpr int32 MaxLevel = 4;
};
