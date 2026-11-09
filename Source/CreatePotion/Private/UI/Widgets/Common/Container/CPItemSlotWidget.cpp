// CPItemSlotWidget.h

#include "UI/Widgets/Common/Container/CPItemSlotWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

#include "CreatePotion.h"   // 로그용 헤더
#include "Data/CPForageableItemData.h"
#include "Components/CPItemContainerComponent.h"	// CPContainerItem 구조체
#include "Character/CPPlayerController.h"			// 상호작용하는 대상의 컨테이너를 가지고 있음
#include "UI/Context/CPContainerContextBase.h"		// Context 분기를 처리할 클래스
#include "UI/Widgets/Common/Container/CPItemDetailPopupWidget.h"
#include "Data/CPTagDefinitionTypes.h"				// 태그 표시 이름 조회

void UCPItemSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 마우스 클릭 이벤트를 이 클래스가 처리할 수 있도록 Visible로 설정
	SetVisibility(ESlateVisibility::Visible);

	// 아이콘 영역 비율 적용 (중앙 기준 렌더 스케일)
	if (IconScaleBox)
	{
		IconScaleBox->SetRenderScale(FVector2D(IconScale));
	}

	if (Img_Background && !bShowSlotBackground)
	{
		Img_Background->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 이름/태그 박스 추가 이동 (렌더 전용, 레이아웃 공간은 차지하지 않음)
	if (ItemInfoBox && !FMath::IsNearlyZero(InfoTextOffsetY))
	{
		ItemInfoBox->SetRenderTranslation(FVector2D(0.f, InfoTextOffsetY));
	}

	if (ItemIcon)
	{
		ItemIcon->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	if (StackText)
	{
		StackText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	ClearSlot();
}

void UCPItemSlotWidget::NativeDestruct()
{
	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer()))
	{
		if (UCPItemDetailPopupWidget* Popup = PC->JustGetItemDetailPopup())
		{
			if (IsValid(Popup))
			{
				Popup->HideDetail();
			}
		}
	}

	Super::NativeDestruct();
}

void UCPItemSlotWidget::UpdateSlot(const FContainerItem& ItemData)
{
	CachedItemData = ItemData; // FContainerItem 구조체를 전달받으면 캐싱
	bIsUnknownSilhouette = false;	// 새 데이터가 들어오면 실루엣 상태 해제
	this->SlotGridIndex = ItemData.GridIndex;	// 아이템의 GridIndex로 업데이트

	// 유효한 아이템 데이터가 있는지 확인
	if (ItemData.Instance.SourceItemData)
	{
		// 아이콘 텍스쳐
		UTexture2D* LoadedTexture = ItemData.Instance.SourceItemData->Icon.LoadSynchronous();
		if (LoadedTexture)
		{
			ItemIcon->SetBrushFromTexture(LoadedTexture, bMatchIconTextureSize);
		}

		// SelfHitTestInvisible은 이미지는 보이되, 마우스 클릭은 통과시키라는 설정
		ItemIcon->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

		if (LiquidImage)
		{
			// 포션일 때(CurrentEffects 배열에 내용물이 있을 때)만 액체 이미지를 표시
			if (ItemData.Instance.IsPotion())
			{
				LiquidImage->SetColorAndOpacity(ItemData.Instance.GetLiquidColor());
				LiquidImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
			else
			{
				LiquidImage->SetVisibility(ESlateVisibility::Collapsed); // 일반 재료는 액체 이미지 표시 x
			}
		}

		// 스택 텍스트
		if (ItemData.Stacked > 1)
		{
			StackText->SetText(FText::AsNumber(ItemData.Stacked));
			StackText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			// 1개일 때는 수량을 표시하지 않도록 숨기기
			StackText->SetVisibility(ESlateVisibility::Collapsed);
		}

		// 슬롯 하단 이름/태그 (바인딩된 WBP에서만 표시)
		UpdateInfoText(ItemData.Instance);
	}
	else
	{
		ClearSlot();	// 데이터가 없으면 빈 칸 처리
	}
}

void UCPItemSlotWidget::ClearSlot()
{
	CachedItemData = FContainerItem();	// 기본 생성자 호출을 통해 빈 구조체로 초기화
	this->SlotGridIndex = -1;		// Slot의 index도 초기화

	// 아이콘과 텍스트를 모두 Collapsed 처리
	if (ItemIcon)
	{
		ItemIcon->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (StackText)
	{
		StackText->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 빈 칸에는 액체 이미지도 표시하지 않음
	if (LiquidImage)
	{
		LiquidImage->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 빈 칸에는 이름/태그도 표시하지 않음
	if (ItemNameText)
	{
		ItemNameText->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (ItemTagText)
	{
		ItemTagText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCPItemSlotWidget::UpdateInfoText(const FCPItemInstance& Instance)
{
	if (ItemNameText)
	{
		ItemNameText->SetText(Instance.GetDisplayName());
		ItemNameText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	if (ItemTagText)
	{
		// 태그 이름 조합은 CPItemDetailPopupWidget::ShowDetail과 같은 방식
		TArray<FText> TagNames;
		for (const FGameplayTag& Tag : Instance.GetDisplayTags())
		{
			TagNames.Add(FCPTagDefinitionLookup::GetDisplayName(Tag));
		}

		if (TagNames.Num() == 0)
		{
			ItemTagText->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			ItemTagText->SetText(FText::Join(FText::FromString(TEXT(", ")), TagNames));
			ItemTagText->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

void UCPItemSlotWidget::SetUnknownSilhouette(bool bUnknown, UTexture2D* SilhouetteTexture)
{
	if (!bUnknown || !SilhouetteTexture)
	{
		UpdateSlot(CachedItemData);	// 원래 아이콘/액체색 복원
		return;
	}

	bIsUnknownSilhouette = true;

	if (ItemIcon)
	{
		ItemIcon->SetBrushFromTexture(SilhouetteTexture, bMatchIconTextureSize);
	}

	if (LiquidImage)
	{
		LiquidImage->SetVisibility(ESlateVisibility::Collapsed);
	}

	// 미확인 포션은 이름/효과 태그를 노출하지 않음
	if (ItemNameText)
	{
		ItemNameText->SetText(FText::FromString(TEXT("???")));
	}

	if (ItemTagText)
	{
		ItemTagText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCPItemSlotWidget::SetSlotHighlighted(bool bInHighlighted)
{
	if (HighlightBorder)
	{
		HighlightBorder->SetVisibility(bInHighlighted ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

FReply UCPItemSlotWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			// 더블 클릭이 들어왔으므로, 대기 중이던 일반(한 번) 좌클릭 타이머를 즉시 취소
			CancelLeftClickCheckHandler();
		}

		if (CachedItemData.Instance.SourceItemData && OwnerContainer)
		{
			if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer()))
			{
				if (PC->CurrentContextHandler)
				{
					bool bHandled = PC->CurrentContextHandler->HandleLeftDoubleClick(this);
					return bHandled ? FReply::Handled() : Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
				}
			}
		}
	}

	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

int32 UCPItemSlotWidget::GetClickedSlotGridIndex(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) const
{
	if (!OwnerContainer || !CachedItemData.Instance.SourceItemData)
	{
		return SlotGridIndex;
	}

	// 이 위젯(아이템)이 실제로 차지하는 칸 수 (회전 반영)
	int32 ItemW = CachedItemData.bIsRotated ? CachedItemData.Instance.SourceItemData->ContainerSizeY : CachedItemData.Instance.SourceItemData->ContainerSizeX;
	int32 ItemH = CachedItemData.bIsRotated ? CachedItemData.Instance.SourceItemData->ContainerSizeX : CachedItemData.Instance.SourceItemData->ContainerSizeY;

	// 위젯 내부에서 마우스가 클릭된 로컬 좌표 (위젯 전체 크기 대비 비율)
	FVector2D LocalPos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	FVector2D LocalSize = InGeometry.GetLocalSize();

	// "그 칸들 중 몇 번째 칸을 클릭했는지" 역산
	int32 SubCol = FMath::Clamp(FMath::FloorToInt(LocalPos.X / (LocalSize.X / ItemW)), 0, ItemW - 1);
	int32 SubRow = FMath::Clamp(FMath::FloorToInt(LocalPos.Y / (LocalSize.Y / ItemH)), 0, ItemH - 1);

	// 아이템 원점(SlotGridIndex) + 클릭한 하위 칸 오프셋을 더해서 실제 그리드 좌표 계산
	int32 OriginCol = SlotGridIndex % OwnerContainer->Columns;
	int32 OriginRow = SlotGridIndex / OwnerContainer->Columns;

	int32 ActualCol = OriginCol + SubCol;
	int32 ActualRow = OriginRow + SubRow;

	return ActualRow * OwnerContainer->Columns + ActualCol;
}

void UCPItemSlotWidget::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);

	if (!CachedItemData.Instance.IsValid())
	{
		return; // 빈 슬롯이면 표시할 게 없음
	}

	if (bIsUnknownSilhouette)
	{
		return; // 미확인 포션은 상세 팝업으로 효과가 노출되지 않게
	}

	ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer());
	if (!PC)
	{
		return;
	}

	// 뭔가를 들고 있는(Holding 중인) 상태에서는 상세정보 UI를 띄우지 않음
	if (PC->IsHoldingItem())
	{
		return;
	}

	if (UCPItemDetailPopupWidget* Popup = PC->GetOrCreateItemDetailPopup())
	{
		Popup->ShowDetail(CachedItemData.Instance);
	}
}

void UCPItemSlotWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);

	if (ACPPlayerController* PC = Cast<ACPPlayerController>(GetOwningPlayer()))
	{
		if (UCPItemDetailPopupWidget* Popup = PC->GetOrCreateItemDetailPopup())
		{
			Popup->HideDetail();
		}
	}
}
