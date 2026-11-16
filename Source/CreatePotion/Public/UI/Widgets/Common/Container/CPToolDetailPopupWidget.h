#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseFixedWidget.h"
#include "CPToolDetailPopupWidget.generated.h"

class UImage;
class UTextBlock;
struct FCPToolSlotInfo;

// 도구 칸에 커서를 올렸을 때 커서를 따라다니며 도구 정보를 보여주는 팝업
UCLASS()
class CREATEPOTION_API UCPToolDetailPopupWidget : public UCPBaseFixedWidget
{
	GENERATED_BODY()

public:
	// 도구 정보를 채우고 커서 옆에 표시
	void ShowDetail(const FCPToolSlotInfo& Info);

	// 팝업을 숨김
	void HideDetail();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 화면 밖으로 나가지 않는 커서 옆 위치로 옮김
	void UpdatePositionToMouse();

private:
	// 해금된 도구의 레벨 표기 형식({0} = 현재 레벨, {1} = 최대 레벨)
	UPROPERTY(EditDefaultsOnly, Category = "ToolDetail")
	FText LevelFormat = FText::FromString(TEXT("Lv.{0} / {1}"));

	// 미해금 도구의 레벨 자리에 표시할 문구
	UPROPERTY(EditDefaultsOnly, Category = "ToolDetail")
	FText LockedText = FText::FromString(TEXT("미해금"));

	// 데미지 표기 형식({0} = 타격당 데미지)
	UPROPERTY(EditDefaultsOnly, Category = "ToolDetail")
	FText DamageFormat = FText::FromString(TEXT("타격 피해 {0}"));

	// 도구 이름
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	// 도구 아이콘
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ToolIcon;

	// 레벨 또는 미해금 문구
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LevelText;

	// 타격당 데미지(해금된 도구에만 표시)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DamageText;

	// 도구 설명(비어 있으면 숨김)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText;
};