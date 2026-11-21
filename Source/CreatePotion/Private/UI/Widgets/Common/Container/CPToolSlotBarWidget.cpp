#include "UI/Widgets/Common/Container/CPToolSlotBarWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"

#include "Character/CPPlayerController.h"
#include "Character/CPToolHarvestComponent.h"
#include "Components/CPHandItemContainerComponent.h"
#include "GameInstance/Subsystem/CPToolProgressSubsystem.h"
#include "UI/Widgets/Common/Container/CPToolDetailPopupWidget.h"
#include "UI/Widgets/Common/Container/CPToolSlotWidget.h"

void UCPToolSlotBarWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UGameInstance* GI = GetGameInstance();
	if (UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr)
	{
		ToolLevelChangedHandle = Progress->OnToolLevelChanged.AddUObject(
			this, &UCPToolSlotBarWidget::HandleToolLevelChanged);
	}

	RefreshSlots();
}

void UCPToolSlotBarWidget::NativeDestruct()
{
	UGameInstance* GI = GetGameInstance();
	if (UCPToolProgressSubsystem* Progress = GI ? GI->GetSubsystem<UCPToolProgressSubsystem>() : nullptr)
	{
		Progress->OnToolLevelChanged.Remove(ToolLevelChangedHandle);
	}
	ToolLevelChangedHandle.Reset();

	if (DetailPopup)
	{
		DetailPopup->RemoveFromParent();
		DetailPopup = nullptr;
	}

	Super::NativeDestruct();
}

void UCPToolSlotBarWidget::RefreshSlots()
{
	if (!WidgetTree)
	{
		return;
	}

	const APawn* Pawn = GetOwningPlayerPawn();
	const UCPToolHarvestComponent* ToolComponent = Pawn
		? Pawn->FindComponentByClass<UCPToolHarvestComponent>() : nullptr;

	// 계층 순서대로 만나는 N번째 칸이 Tools[N]을 표시한다
	int32 ToolIndex = 0;
	WidgetTree->ForEachWidget([this, ToolComponent, &ToolIndex](UWidget* Widget)
	{
		UCPToolSlotWidget* ToolSlot = Cast<UCPToolSlotWidget>(Widget);
		if (!ToolSlot)
		{
			return;
		}

		ToolSlot->SetToolInfo(ToolComponent ? ToolComponent->GetToolSlotInfo(ToolIndex) : FCPToolSlotInfo());
		ToolSlot->OnHoverChanged.BindUObject(this, &UCPToolSlotBarWidget::HandleSlotHoverChanged);
		ToolSlot->OnClicked.BindUObject(this, &UCPToolSlotBarWidget::HandleSlotClicked);
		++ToolIndex;
	});

	// 커서가 올라가 있는 칸의 팝업도 새 정보로 다시 채운다
	if (ToolComponent && HoveredToolIndex != INDEX_NONE && DetailPopup
		&& DetailPopup->GetVisibility() != ESlateVisibility::Collapsed)
	{
		DetailPopup->ShowDetail(ToolComponent->GetToolSlotInfo(HoveredToolIndex));
	}
}

void UCPToolSlotBarWidget::HideDetail()
{
	HoveredToolIndex = INDEX_NONE;

	if (DetailPopup)
	{
		DetailPopup->HideDetail();
	}
}

void UCPToolSlotBarWidget::HandleSlotHoverChanged(const FCPToolSlotInfo& Info, bool bHovered)
{
	if (!bHovered)
	{
		HideDetail();
		return;
	}

	HoveredToolIndex = Info.ToolIndex;

	if (Info.Tool == ECPHarvestTool::None)
	{
		return; // 도구가 없는 칸이면 표시할 게 없음
	}

	// 아이템을 집은 상태에서는 상세 팝업을 띄우지 않음(아이템 칸과 같은 규칙)
	const ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (PC && PC->LeftClickPickedContainer->IsHoldingItem())
	{
		return;
	}

	if (UCPToolDetailPopupWidget* Popup = GetOrCreateDetailPopup())
	{
		Popup->ShowDetail(Info);
	}
}

bool UCPToolSlotBarWidget::HandleSlotClicked(const FCPToolSlotInfo& Info)
{
	// 빈 칸과 미해금 도구는 장착할 수 없으므로 클릭을 처리하지 않는다
	if (Info.Tool == ECPHarvestTool::None || Info.Level <= 0)
	{
		return false;
	}

	// 아이템을 집은 상태의 클릭은 장착으로 쓰지 않는다
	const ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (PC && PC->LeftClickPickedContainer->IsHoldingItem())
	{
		return false;
	}

	APawn* Pawn = GetOwningPlayerPawn();
	UCPToolHarvestComponent* ToolComponent = Pawn
		? Pawn->FindComponentByClass<UCPToolHarvestComponent>() : nullptr;
	if (!ToolComponent)
	{
		return false;
	}

	ToolComponent->ToggleToolFromUI(Info.ToolIndex);
	RefreshSlots();
	return true;
}

void UCPToolSlotBarWidget::HandleToolLevelChanged(ECPHarvestTool Tool, int32 NewLevel)
{
	RefreshSlots();
}

UCPToolDetailPopupWidget* UCPToolSlotBarWidget::GetOrCreateDetailPopup()
{
	if (!IsValid(DetailPopup) && DetailPopupClass)
	{
		if (APlayerController* PC = GetOwningPlayer())
		{
			DetailPopup = CreateWidget<UCPToolDetailPopupWidget>(PC, DetailPopupClass);
			if (DetailPopup)
			{
				DetailPopup->AddToViewport(150);
			}
		}
	}

	return DetailPopup;
}