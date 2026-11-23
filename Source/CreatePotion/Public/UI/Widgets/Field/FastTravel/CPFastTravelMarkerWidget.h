// CPFastTravelMarkerWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPFastTravelMarkerWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DELEGATE_OneParam(FCPOnFastTravelMarkerClicked, FName /*AreaId*/);

/**
 * 빠른 이동 맵 위의 지역 마커 (버튼 + 이름)
 */
UCLASS()
class CREATEPOTION_API UCPFastTravelMarkerWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

public:
	void InitMarker(FName InAreaId, const FText& InDisplayName);

	FName GetAreaId() const { return AreaId; }

	FCPOnFastTravelMarkerClicked OnMarkerClicked;

protected:
	virtual void BindEvents() override;
	virtual void UnbindEvents() override;

private:
	UFUNCTION()
	void HandleButtonClicked();

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> MarkerButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

private:
	FName AreaId;
};
