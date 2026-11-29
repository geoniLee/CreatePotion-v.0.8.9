#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPToolSlotWidget.generated.h"

class UImage;
class UTextBlock;
class UWidget;

// 커서가 도구 칸에 들어왔는지(true) 나갔는지(false)를 그 칸의 표시 정보와 함께 알림
DECLARE_DELEGATE_TwoParams(FCPToolSlotHoverChanged, const FCPToolSlotInfo&, bool);

// 채집 도구 하나의 아이콘·레벨·잠금 상태를 보여주는 칸
UCLASS()
class CREATEPOTION_API UCPToolSlotWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

public:
	// 표시할 도구 정보를 바꾸고 칸을 다시 그림
	void SetToolInfo(const FCPToolSlotInfo& InInfo);

	// 커서 진입·이탈을 도구 칸 묶음에 전달
	FCPToolSlotHoverChanged OnHoverChanged;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	// 이 칸이 지금 표시하는 도구 정보
	UPROPERTY(BlueprintReadOnly, Category = "Tool|Slot")
	FCPToolSlotInfo Info;

	// 해금된 도구의 레벨 표기 형식({0} = 현재 레벨)
	UPROPERTY(EditAnywhere, Category = "Tool|Slot")
	FText LevelFormat = FText::FromString(TEXT("Lv.{0}"));

	// 도구 아이콘
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> ToolIcon;

	// 칸 구석의 레벨 글자(해금된 도구에만 표시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	// 미해금 도구 위에 덮는 위젯(어둡게 하는 이미지, 자물쇠 등)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> LockedOverlay;
	
	// 장착 중인 도구에만 보이는 강조 테두리
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> EquippedBorder;

	// 칸 아래의 장착 키 그림(그림이 지정된 도구에서 글자 대신 표시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> KeyIcon;
};