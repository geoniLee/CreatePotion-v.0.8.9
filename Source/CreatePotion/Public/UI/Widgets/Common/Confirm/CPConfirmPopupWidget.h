// CPConfirmPopupWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBasePopupWidget.h"
#include "CPConfirmPopupWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCPOnConfirmPopupResult);

/**
 * 공용 확인/취소 팝업
 * - SetMessage로 문구 지정 후 OnConfirmed / OnCancelled 구독
 * - 버튼 클릭 시 스스로 닫힌 뒤 결과 델리게이트 호출
 * - ESC = 취소
 */
UCLASS()
class CREATEPOTION_API UCPConfirmPopupWidget : public UCPBasePopupWidget
{
	GENERATED_BODY()

public:
	UCPConfirmPopupWidget();

	UFUNCTION(BlueprintCallable, Category = "Confirm")
	void SetMessage(const FText& InMessage);

	virtual bool HandleEscape() override;

public:
	UPROPERTY(BlueprintAssignable, Category = "Confirm")
	FCPOnConfirmPopupResult OnConfirmed;

	UPROPERTY(BlueprintAssignable, Category = "Confirm")
	FCPOnConfirmPopupResult OnCancelled;

protected:
	virtual void BindEvents() override;
	virtual void UnbindEvents() override;

private:
	UFUNCTION()
	void HandleConfirmClicked();

	UFUNCTION()
	void HandleCancelClicked();

	// 닫은 뒤 결과 전달 (중복 호출 방지)
	void Finish(bool bConfirmed);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ConfirmButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CancelButton;

private:
	bool bFinished = false;
};
