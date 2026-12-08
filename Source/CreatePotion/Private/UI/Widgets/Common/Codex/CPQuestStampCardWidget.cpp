// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Codex/CPQuestStampCardWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
//include "Kismet/GameplayStatics.h"
//include "Sound/SoundBase.h"

void UCPQuestStampCardWidget::SetStampCount(int32 InStampCount, int32 InCompletedCount, bool bAnimateNewest)
{
	// 미리보기/목업용: 퀘스트 정보 없이 앞에서부터 채움
	Slots.Reset();
	StampCount = FMath::Clamp(InStampCount, 1, 8);
	CompletedCount = FMath::Clamp(InCompletedCount, 0, StampCount);
	RebuildStamps();

	if (bAnimateNewest) ApplyStampAnimStart();
}

void UCPQuestStampCardWidget::SetQuestSlots(const TArray<FCPQuestStampSlot>& InSlots, bool bAnimateNewest)
{
	Slots = InSlots;
	StampCount = FMath::Clamp(Slots.Num(), 1, 8);
	RebuildStamps();

	if (bAnimateNewest) ApplyStampAnimStart();
}

void UCPQuestStampCardWidget::ApplyFocusState(FName FocusedQuestID)
{
	for (UCPNPCQuestButtonWidget* SlotButton : SlotButtons){
		if (SlotButton) SlotButton->ApplyFocusState(FocusedQuestID);
	}
}

void UCPQuestStampCardWidget::HandleSlotClicked(FName QuestID)
{
	OnStampClicked.Broadcast(QuestID);
}

void UCPQuestStampCardWidget::ApplyStampAnimStart()
{
	if (!NewestStamp) return;

	// 시작 상태: 크고 투명하게, 기울어진 채로
	AnimatingStamp = NewestStamp;
	StampAnimElapsed = -StampAnimDelay;
	bStampImpactPlayed = false;
	AnimatingStamp->SetRenderOpacity(0.f);
	AnimatingStamp->SetRenderScale(FVector2D(StampStartScale));
	AnimatingStamp->SetRenderTransformAngle(StampStartAngle);
}

void UCPQuestStampCardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!AnimatingStamp) return;

	StampAnimElapsed += InDeltaTime;
	if (StampAnimElapsed < 0.f) return;

	if (StampAnimElapsed < StampAnimDuration){
		// 내려찍기: 가속하며 작아짐
		const float Alpha = StampAnimElapsed / StampAnimDuration;
		const float Eased = Alpha * Alpha;
		AnimatingStamp->SetRenderOpacity(FMath::Clamp(Alpha * 2.f, 0.f, 1.f));
		AnimatingStamp->SetRenderScale(FVector2D(FMath::Lerp(StampStartScale, 1.f, Eased)));
		AnimatingStamp->SetRenderTransformAngle(FMath::Lerp(StampStartAngle, 0.f, Eased));
		return;
	}

	if (!bStampImpactPlayed){
		bStampImpactPlayed = true;
		AnimatingStamp->SetRenderOpacity(1.f);
		AnimatingStamp->SetRenderTransformAngle(0.f);
		if (StampSound) UGameplayStatics::PlaySound2D(this, StampSound);
	}

	// 찍힌 뒤 0.9 → 1.0 으로 살짝 튕김
	const float BounceAlpha = (StampAnimElapsed - StampAnimDuration) / StampBounceDuration;
	if (BounceAlpha < 1.f){
		const float Scale = 1.f - 0.1f * FMath::Sin(BounceAlpha * PI);
		AnimatingStamp->SetRenderScale(FVector2D(Scale));
		return;
	}

	AnimatingStamp->SetRenderScale(FVector2D(1.f));
	AnimatingStamp = nullptr;
}

void UCPQuestStampCardWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	RebuildStamps();
}

FVector2D UCPQuestStampCardWidget::GetCircleCenter(int32 Index) const
{
	const float CenterY = CardSize.Y * 0.5f;
	const float HalfRow = RowOffsetY * 0.5f;

	// 원이 1개면 가운데
	if (StampCount <= 1) return FVector2D(CardSize.X * 0.5f, CenterY);

	const float Usable = CardSize.X - HorizontalPadding * 2.f;
	const float X = HorizontalPadding + Usable * Index / (StampCount - 1);
	// 짝수 칸은 위 줄, 홀수 칸은 아래 줄
	const float Y = (Index % 2 == 0) ? CenterY - HalfRow : CenterY + HalfRow;
	return FVector2D(X, Y);
}

void UCPQuestStampCardWidget::RebuildStamps()
{
	if (!StampCanvas || !WidgetTree) return;
	StampCanvas->ClearChildren();
	SlotButtons.Reset();
	NewestStamp = nullptr;
	AnimatingStamp = nullptr;

	const int32 Count = FMath::Clamp(StampCount, 1, 8);
	const int32 Completed = FMath::Clamp(CompletedCount, 0, Count);

	// 선을 먼저 추가해서 원 뒤에 그려지게 한다
	if (LineTexture){
		for (int32 i = 0; i + 1 < Count; ++i){
			const FVector2D From = GetCircleCenter(i);
			const FVector2D To = GetCircleCenter(i + 1);
			const FVector2D Delta = To - From;

			UImage* Line = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Line->SetBrushFromTexture(LineTexture);
			Line->SetRenderTransformAngle(FMath::RadiansToDegrees(FMath::Atan2(Delta.Y, Delta.X)));

			if (UCanvasPanelSlot* LineSlot = StampCanvas->AddChildToCanvas(Line)){
				LineSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				LineSlot->SetPosition((From + To) * 0.5f);
				LineSlot->SetSize(FVector2D(Delta.Size(), LineThickness));
			}
		}
	}

	for (int32 i = 0; i < Count; ++i){
		const FVector2D Center = GetCircleCenter(i);

		if (CircleTexture){
			UImage* Circle = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Circle->SetBrushFromTexture(CircleTexture);
			if (UCanvasPanelSlot* CircleSlot = StampCanvas->AddChildToCanvas(Circle)){
				CircleSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				CircleSlot->SetPosition(Center);
				CircleSlot->SetSize(CircleSize);
			}
		}

		const bool bStamped = Slots.IsValidIndex(i) ? Slots[i].bCompleted : i < Completed;
		if (StampTexture && bStamped){
			UImage* Stamp = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			Stamp->SetBrushFromTexture(StampTexture);
			if (UCanvasPanelSlot* StampSlot = StampCanvas->AddChildToCanvas(Stamp)){
				StampSlot->SetAlignment(FVector2D(0.5f, 0.5f));
				StampSlot->SetPosition(Center);
				StampSlot->SetSize(CircleSize * StampScale);
			}
			Stamp->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
			NewestStamp = Stamp;
		}
	}

	// 라벨 + 클릭 영역은 원/도장 위에 추가
	for (int32 i = 0; i < Count && Slots.IsValidIndex(i); ++i){
		const FCPQuestStampSlot& SlotInfo = Slots[i];
		if (SlotInfo.QuestID.IsNone()) continue; // 빈 칸: 라벨 없음

		const bool bTopRow = (Count <= 1) || (i % 2 == 0);
		const TSubclassOf<UCPNPCQuestButtonWidget> SlotClass = bTopRow ? TopSlotButtonClass : BottomSlotButtonClass;
		if (!SlotClass) continue;

		UCPNPCQuestButtonWidget* SlotButton = CreateWidget<UCPNPCQuestButtonWidget>(this, SlotClass);
		if (!SlotButton) continue;
		SlotButton->SetQuest(SlotInfo.QuestID, SlotInfo.bCompleted ? SlotInfo.Title : LockedTitleText);

		if (UCanvasPanelSlot* ButtonSlot = StampCanvas->AddChildToCanvas(SlotButton)){
			const FVector2D Center = GetCircleCenter(i);
			const float HalfCircle = CircleSize.Y * 0.5f;
			// 위 줄: 원 아래 끝 기준으로 위로 펼침 / 아래 줄: 원 위 끝 기준으로 아래로 펼침
			ButtonSlot->SetAlignment(FVector2D(0.5f, bTopRow ? 1.f : 0.f));
			ButtonSlot->SetPosition(Center + FVector2D(0.f, bTopRow ? HalfCircle : -HalfCircle));
			ButtonSlot->SetSize(SlotButtonSize);
		}

		if (SlotInfo.bCompleted){
			SlotButton->ApplyFocusState(NAME_None);
			SlotButton->OnNPCQuestButtonClicked.AddDynamic(this, &UCPQuestStampCardWidget::HandleSlotClicked);
			SlotButtons.Add(SlotButton);
		}else{
			// ??? 표시 + 클릭 불가
			SlotButton->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}
