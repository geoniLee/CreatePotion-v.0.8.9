#include "UI/Widgets/Common/Interaction/CPHarvestMinigameWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Brushes/SlateColorBrush.h"

namespace
{
    void Place(UWidget* Widget, FVector2D Position, FVector2D Size)
    {
        if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            Slot->SetAnchors(FAnchors(0.5f, 0.5f));
            Slot->SetAlignment(FVector2D(0.5f, 0.5f));
            Slot->SetPosition(Position);
            Slot->SetSize(Size);
        }
    }
}

void UCPHarvestMinigameWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    
    SetIsFocusable(false);
    
    if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
    
    Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
    WidgetTree->RootWidget = Canvas;

    auto MakeBar = [this](const TCHAR* Name, FLinearColor Color)
    {
        UBorder* Bar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), FName(Name));
        Bar->SetBrush(FSlateColorBrush(FLinearColor::White));
        Bar->SetBrushColor(Color);
        Canvas->AddChildToCanvas(Bar);
        return Bar;
    };
    
    auto MakeLabel = [this](const TCHAR* Name)
    {
        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(Name));
        Label->SetJustification(ETextJustify::Center);
        Canvas->AddChildToCanvas(Label);
        return Label;
    };
    
    Track = MakeBar(TEXT("Track"), FLinearColor(0.08f, 0.08f, 0.08f, 0.95f));
    Zone = MakeBar(TEXT("Zone"), FLinearColor(0.1f, 0.65f, 0.25f, 1.f));
    MinigameCursor = MakeBar(TEXT("Cursor"), FLinearColor(1.f, 0.8f, 0.1f, 1.f));
    Title = MakeLabel(TEXT("Title"));
    Status = MakeLabel(TEXT("Status"));
    SequenceText = MakeLabel(TEXT("Sequence"));
    Place(Title, FVector2D(0, -220), FVector2D(800, 40));
    Place(Status, FVector2D(0, 200), FVector2D(900, 70));
    Place(SequenceText, FVector2D(0, 0), FVector2D(1000, 160));
    SequenceText->SetAutoWrapText(true);
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UCPHarvestMinigameWidget::UpdateView(const FCPHarvestSessionView& View)
{
    if (!Canvas || !Track || !Zone || !MinigameCursor || !Title || !Status || !SequenceText) return;
    
    const bool bSequence = View.Method == ECPHarvestMethod::Sequence;
    const bool bSustain = View.Method == ECPHarvestMethod::Sustain;
    const ESlateVisibility BarVisibility = bSequence ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible;
    Track->SetVisibility(BarVisibility);
    Zone->SetVisibility(BarVisibility);
    MinigameCursor->SetVisibility(BarVisibility);
    SequenceText->SetVisibility(bSequence ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    Title->SetText(FText::FromString(bSequence ? TEXT("순서 입력 채집")
        : bSustain ? TEXT("연속 유지 채집") : TEXT("타이밍 채집")));

    const float Min = FMath::Clamp(View.ZoneMin, 0.f, 1.f);
    const float Max = FMath::Clamp(View.ZoneMax, Min, 1.f);
    const float Position = FMath::Clamp(View.Cursor, 0.f, 1.f);
    
    if (bSustain)
    {
        Place(Track, FVector2D::ZeroVector, FVector2D(80, 300));
        Place(Zone, FVector2D(0, (0.5f - (Min + Max) * 0.5f) * 300),
            FVector2D(80, (Max - Min) * 300));
        Place(MinigameCursor, FVector2D(0, (0.5f - Position) * 300), FVector2D(90, 4));
    }
    
    else if (!bSequence)
    {
        Place(Track, FVector2D::ZeroVector, FVector2D(500, 30));
        Place(Zone, FVector2D(((Min + Max) * 0.5f - 0.5f) * 500, 0),
            FVector2D((Max - Min) * 500, 30));
        Place(MinigameCursor, FVector2D((Position - 0.5f) * 500, 0), FVector2D(4, 45));
    }
    
    if (bSequence)
    {
        FString Line;
        
        for (int32 Index = 0; Index < View.Keys.Num(); ++Index)
        {
            const FString Key = View.Keys[Index].GetDisplayName().ToString();
            if (Index < View.CurrentIndex) Line += FString::Printf(TEXT("(%s) "), *Key);
            else if (Index == View.CurrentIndex) Line += FString::Printf(TEXT("[%s] "), *Key);
            else Line += Key + TEXT(" ");
        }
        
        SequenceText->SetText(FText::FromString(Line));
    }
    
    FString Message;
    
    if (View.Phase == ECPInteractionPhase::Preparing)
    {
        Message = View.PreparationRemaining > 0.f
            ? FString::Printf(TEXT("준비 %.1f초"), View.PreparationRemaining)
            : View.bWaitingForOtherKeys ? TEXT("다른 키와 마우스 버튼을 놓으세요") : TEXT("방향 정렬 중");
    }
    
    else if (bSustain)
        Message = FString::Printf(TEXT("누르면 상승 / 놓으면 하강   연속 유지 %.0f%%"), View.Progress * 100.f);
    
    else if (bSequence)
        Message = FString::Printf(TEXT("남은 시간 %.1f초 / [ ]부터 순서대로 입력 / 오입력 또는 Esc는 실패"),
        View.TimeRemaining);
    
    else Message = TEXT("상호작용 키를 놓은 뒤 다시 눌러 판정 / 다른 입력은 실패");
    
    Status->SetText(FText::FromString(Message));
}