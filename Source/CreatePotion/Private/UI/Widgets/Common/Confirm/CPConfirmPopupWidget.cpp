// CPConfirmPopupWidget.cpp

#include "UI/Widgets/Common/Confirm/CPConfirmPopupWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"

UCPConfirmPopupWidget::UCPConfirmPopupWidget()
{
	InputMode = ECPInputMode::UIOnly;
	bCanCloseByEscape = true;
}

void UCPConfirmPopupWidget::SetMessage(const FText& InMessage)
{
	if (MessageText)
	{
		MessageText->SetText(InMessage);
	}
}

bool UCPConfirmPopupWidget::HandleEscape()
{
	Finish(false);
	return true;
}

void UCPConfirmPopupWidget::BindEvents()
{
	Super::BindEvents();
	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.AddUniqueDynamic(this, &UCPConfirmPopupWidget::HandleConfirmClicked);
	}
	if (CancelButton)
	{
		CancelButton->OnClicked.AddUniqueDynamic(this, &UCPConfirmPopupWidget::HandleCancelClicked);
	}
}

void UCPConfirmPopupWidget::UnbindEvents()
{
	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.RemoveDynamic(this, &UCPConfirmPopupWidget::HandleConfirmClicked);
	}
	if (CancelButton)
	{
		CancelButton->OnClicked.RemoveDynamic(this, &UCPConfirmPopupWidget::HandleCancelClicked);
	}
	Super::UnbindEvents();
}

void UCPConfirmPopupWidget::HandleConfirmClicked()
{
	Finish(true);
}

void UCPConfirmPopupWidget::HandleCancelClicked()
{
	Finish(false);
}

void UCPConfirmPopupWidget::Finish(bool bConfirmed)
{
	if (bFinished) return;
	bFinished = true;

	// 먼저 닫아서 팝업 스택/입력 모드를 정리한 뒤 결과 전달
	RequestClose();

	if (bConfirmed)
	{
		OnConfirmed.Broadcast();
	}
	else
	{
		OnCancelled.Broadcast();
	}
	OnConfirmed.Clear();
	OnCancelled.Clear();
}
