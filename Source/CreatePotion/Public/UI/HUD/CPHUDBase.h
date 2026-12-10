// CPHUDBase.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameplayTagContainer.h"
#include "CPHUDBase.generated.h"

class UCPUIManagerSubsystem;
class UCPCommonNotificationWidget;
class UCPForageableItemData;
class UCPNPCDataAsset;
class UCPNewPotionNotifWidget;
struct FCPItemInstance;
enum class ECPHarvestTool : uint8;
/**
 * 모든 맵에서 공통적으로 적용하는 UI용 HUD
 */
UCLASS()
class CREATEPOTION_API ACPHUDBase : public AHUD
{
	GENERATED_BODY()
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	// 도구 해금 알림의 구독 핸들
	FDelegateHandle ToolUnlockedHandle;

	// 빠른 이동 지역 해금 알림의 구독 핸들
	FDelegateHandle FastTravelUnlockedHandle;

	// 캐싱된 UIManager
	UPROPERTY()
	TObjectPtr<UCPUIManagerSubsystem> CachedUIManager;
	
	// 각 맵에서 적용되는 메인 위젯 클래스
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> MainHUDWidgetClass;

#pragma region CommonPopupWidgets
	
public: 
	UFUNCTION()
	void HandleForageableCodexRegistered(UCPForageableItemData* ItemData);
	
	UFUNCTION()
	void HandleNPCCodexRegistered(UCPNPCDataAsset* NPCData);

	UFUNCTION()
	void HandleNewPotionPickedUp(const FCPItemInstance& Potion);

	UFUNCTION()
	void HandlePotionCodexRegistered(const FCPItemInstance& Potion);

	// 새로 발견한 태그를 도감 알림으로 표시
	UFUNCTION()
	void HandleCodexTagsDiscovered(const TArray<FGameplayTag>& NewTags);
	
	// 도구 해금
	void HandleToolUnlocked(ECPHarvestTool Tool);

	// 빠른 이동 지역 해금
	void HandleFastTravelAreaUnlocked(FName AreaId, const FText& DisplayName);

	// 발견으로 퀘스트가 새로 해금됐을 때 알림
	UFUNCTION()
	void HandleQuestUnlocked(FName QuestID, FName OwningNPCId);
	
protected:
	// 필요한 추가 위젯 켜기
	virtual void OnMainHUDWidgetCreated();
	
protected:
	// --- 모든 맵에서 적용되는 팝업 위젯 클래스 ---
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> QuestJournalWidgetClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> KeyGuideWidgetClass; 
	
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCPCommonNotificationWidget> NotificationWidgetClass;

	// 처음 제작한 포션을 처음 집었을 때 표시할 팝업
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCPNewPotionNotifWidget> NewPotionNotifWidgetClass;
#pragma endregion
};
