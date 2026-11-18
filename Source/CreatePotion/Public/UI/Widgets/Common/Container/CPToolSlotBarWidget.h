#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPToolSlotBarWidget.generated.h"

class UCPToolDetailPopupWidget;

// 인벤토리 아래에 놓이는 도구 칸 묶음. 칸 갱신과 상세 팝업 표시를 맡는다
UCLASS()
class CREATEPOTION_API UCPToolSlotBarWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

public:
	// 플레이어의 도구 설정과 현재 레벨을 다시 읽어 모든 칸을 갱신
	UFUNCTION(BlueprintCallable, Category = "Tool|UI")
	void RefreshSlots();

	// 떠 있는 도구 상세 팝업을 숨김
	void HideDetail();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	// 칸의 커서 진입·이탈에 맞춰 상세 팝업을 띄우거나 숨김
	void HandleSlotHoverChanged(const FCPToolSlotInfo& Info, bool bHovered);
	
	// 칸 좌클릭으로 그 도구를 장착하거나 해제. 클릭을 처리했으면 true
	bool HandleSlotClicked(const FCPToolSlotInfo& Info);

	// 도구 레벨이 바뀌면 칸을 다시 그림
	void HandleToolLevelChanged(ECPHarvestTool Tool, int32 NewLevel);

	// 상세 팝업을 처음 필요할 때 한 번 생성해 반환
	UCPToolDetailPopupWidget* GetOrCreateDetailPopup();

private:
	// 커서를 올렸을 때 띄울 상세 팝업 WBP
	UPROPERTY(EditDefaultsOnly, Category = "Tool|UI")
	TSubclassOf<UCPToolDetailPopupWidget> DetailPopupClass;

	// 생성해 둔 상세 팝업
	UPROPERTY(Transient)
	TObjectPtr<UCPToolDetailPopupWidget> DetailPopup;

	// 도구 레벨 변경 알림의 구독 핸들
	FDelegateHandle ToolLevelChangedHandle;
	
	// 커서가 올라가 있는 칸의 Tools 인덱스(없으면 INDEX_NONE)
	int32 HoveredToolIndex = INDEX_NONE;
};