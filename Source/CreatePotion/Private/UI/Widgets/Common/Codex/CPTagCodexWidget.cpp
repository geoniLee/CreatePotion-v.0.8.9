// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/Common/Codex/CPTagCodexWidget.h"

#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Data/CPTagDefinitionTypes.h"
#include "GameInstance/Subsystem/CPCodexSubsystem.h"
#include "Settings/CPDTSettings.h"
#include "UI/Widgets/Common/Codex/CPCodexCombineRowWidget.h"

void UCPTagCodexWidget::NativeConstruct()
{
	UGameInstance* GameInstance = GetGameInstance();
	CodexSubsystem = GameInstance ? GameInstance->GetSubsystem<UCPCodexSubsystem>() : nullptr;
	Super::NativeConstruct();
	RebuildCombinations();
}

void UCPTagCodexWidget::BindEvents()
{
	Super::BindEvents();
	
	Btn_PreviousSpread->OnClicked.AddUniqueDynamic(this, &UCPTagCodexWidget::ShowPreviousSpread);
	Btn_NextSpread->OnClicked.AddUniqueDynamic(this, &UCPTagCodexWidget::ShowNextSpread);
	
	if (CodexSubsystem){
		CodexSubsystem->OnForageableCodexUpdated.AddUniqueDynamic(this, &UCPTagCodexWidget::RebuildCombinations);
	}
}

void UCPTagCodexWidget::UnbindEvents()
{
	Btn_PreviousSpread->OnClicked.RemoveDynamic(this, &UCPTagCodexWidget::ShowPreviousSpread);
	Btn_NextSpread->OnClicked.RemoveDynamic(this, &UCPTagCodexWidget::ShowNextSpread);
	
	if (CodexSubsystem){
		CodexSubsystem->OnForageableCodexUpdated.RemoveDynamic(this, &UCPTagCodexWidget::RebuildCombinations);
	}
	Super::UnbindEvents();
}

void UCPTagCodexWidget::RebuildCombinations()
{
	if (!VB_LeftTagCombinations || !VB_RightTagCombinations) return;
	
	const UCPDTSettings* DTSettings = GetDefault<UCPDTSettings>();
	UDataTable* TagDefinitionTable = DTSettings ? DTSettings->TagDefinitionTable.LoadSynchronous() : nullptr;
	
	TArray<FCPTagDefinitionRow*> TagRows;
	int32 LeftRowCount = 0;
	int32 RightRowCount = 0;
	int32 CurrentPageIndex = 0;
	bool bHasNextSpread = false;
	
	if (TagDefinitionTable && CodexSubsystem && CombinationRowWidgetClass){
		TagDefinitionTable->GetAllRows<FCPTagDefinitionRow>("TagCodexDefinition", TagRows);
		const double LeftPageHeight = SB_LeftCombinationsPage->GetHeightOverride();
		const double RightPageHeight = SB_RightCombinationsPage->GetHeightOverride();
		double UsedPageHeight = 0.f;
		
		if (!CachedCombinations.IsSet()){
			CacheUniqueCombinations(TagRows);
		}
		
		TArray<FString> TagNames;
		for (const FString& Combination : CachedCombinations.GetValue()){
			// 저장할 때 유지한 좌우 순서대로 태그를 복원한다.
			Combination.ParseIntoArray(TagNames, TEXT("|"));
			const FGameplayTag LeftTag = FGameplayTag::RequestGameplayTag(FName(*TagNames[0]));
			const FGameplayTag RightTag = FGameplayTag::RequestGameplayTag(FName(*TagNames[1]));
			const FGameplayTag ResultTag = FGameplayTag::RequestGameplayTag(FName(*TagNames[2]));

			const FCPTagCodexDisplayData LeftData = MakeTagDisplayData(LeftTag, TagRows);
			const FCPTagCodexDisplayData RightData = MakeTagDisplayData(RightTag, TagRows);
			const FCPTagCodexDisplayData ResultData = MakeTagDisplayData(ResultTag, TagRows);

			const bool bHasDiscoveredLeft =
				CodexSubsystem->IsTagDiscovered(LeftData.Tag) && CodexSubsystem->FindRegisteredItemByTag(LeftData.Tag) != nullptr;
			const bool bHasDiscoveredRight =
				CodexSubsystem->IsTagDiscovered(RightData.Tag) && CodexSubsystem->FindRegisteredItemByTag(RightData.Tag) != nullptr;
			const bool bUseImageRow = bHasDiscoveredLeft || bHasDiscoveredRight;

			TOptional<double>& CachedRowHeight = bUseImageRow ? ImageCombinationsHeight : CombinationsHeight;
			if (!CachedRowHeight.IsSet()){
				// 해당 높이가 계산되지 않았을 경우에만 임시 행을 만들어 높이를 측정한다.
				UCPCodexCombineRowWidget* MeasurementRow = CreateWidget<UCPCodexCombineRowWidget>(this, CombinationRowWidgetClass);
				if (!MeasurementRow) continue;

				MeasurementRow->SetCombinationData(LeftData, RightData, ResultData, bUseImageRow);

				const TSharedRef<SWidget> MeasurementSlateWidget = MeasurementRow->TakeWidget();
				MeasurementRow->ForceLayoutPrepass();
				CachedRowHeight = MeasurementRow->GetDesiredSize().Y;
			}
			
			// 현재 면의 남은 높이에 행이 들어가지 않으면 다음 면에 배정한다.
			const double RowHeight = CachedRowHeight.GetValue();
			const double PageHeight = CurrentPageIndex % 2 == 0 ? LeftPageHeight : RightPageHeight;
			if (UsedPageHeight + RowHeight > PageHeight){
				++CurrentPageIndex;
				UsedPageHeight = 0;
			}
			UsedPageHeight += RowHeight;

			if (CurrentPageIndex < PageIndex) continue;
			if (CurrentPageIndex > PageIndex + 1){
				bHasNextSpread = true;
				break;
			}

			const bool bIsLeftPage = CurrentPageIndex == PageIndex;
			UVerticalBox* PageRows = bIsLeftPage ? VB_LeftTagCombinations.Get() : VB_RightTagCombinations.Get();
			int32& RowCount = bIsLeftPage ? LeftRowCount : RightRowCount;
			
			UCPCodexCombineRowWidget* CombinationRow = Cast<UCPCodexCombineRowWidget>(PageRows->GetChildAt(RowCount));
			if (!CombinationRow){
				CombinationRow = CreateWidget<UCPCodexCombineRowWidget>(this, CombinationRowWidgetClass);
				if (!CombinationRow) continue;

				PageRows->AddChildToVerticalBox(CombinationRow);
			}

			CombinationRow->SetCombinationData(LeftData, RightData, ResultData);
			++RowCount;
		}
	}
	
	if (PageIndex > CurrentPageIndex){
		PageIndex = 0;
		RebuildCombinations();
		return;
	}
	
	// 이번 갱신에서 쓰지 않은 행만 양쪽 목록의 끝에서 제거한다.
	while (VB_LeftTagCombinations->GetChildrenCount() > LeftRowCount){
		VB_LeftTagCombinations->RemoveChildAt(VB_LeftTagCombinations->GetChildrenCount() - 1);
	}
	while (VB_RightTagCombinations->GetChildrenCount() > RightRowCount){
		VB_RightTagCombinations->RemoveChildAt(VB_RightTagCombinations->GetChildrenCount() - 1);
	}
	
	// UI 상태 갱신
	const bool bHasPreviousSpread = PageIndex > 0;
	
	Btn_PreviousSpread->SetIsEnabled(PageIndex > 0);
	Btn_PreviousSpread->SetVisibility(bHasPreviousSpread ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	
	Btn_NextSpread->SetIsEnabled(bHasNextSpread);
	Btn_NextSpread->SetVisibility(bHasNextSpread ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UCPTagCodexWidget::ShowPreviousSpread()
{
	if (PageIndex == 0) return;
	
	PageIndex -= 2;
	RebuildCombinations();
}

void UCPTagCodexWidget::ShowNextSpread()
{
	PageIndex += 2;
	RebuildCombinations();
}

void UCPTagCodexWidget::CacheUniqueCombinations(const TArray<FCPTagDefinitionRow*>& TagRows)
{
	TArray<FString>& UniqueCombinations = CachedCombinations.Emplace();
	TSet<FString> AddedCombinationKeys;

	for (const FCPTagDefinitionRow* TagRow : TagRows){
		if (!TagRow || !TagRow->Tag.IsValid()) continue;

		for (const FCPTagCombinationEntry& Combination : TagRow->Combinations){
			if (!Combination.OtherTag.IsValid() || !Combination.ResultTag.IsValid()) continue;

			const FString CombinationKey = MakeCombinationKey(TagRow->Tag, Combination.OtherTag, Combination.ResultTag);
			if (AddedCombinationKeys.Contains(CombinationKey)) continue;

			AddedCombinationKeys.Add(CombinationKey);

			// 중복 검사 키는 좌우를 정렬하지만, 표시용 문자열은 원래 좌우 순서를 보존한다.
			UniqueCombinations.Add(FString::Printf(TEXT("%s|%s|%s"),
				*TagRow->Tag.ToString(),
				*Combination.OtherTag.ToString(),
				*Combination.ResultTag.ToString()));
		}
	}
}

FString UCPTagCodexWidget::MakeCombinationKey(const FGameplayTag& FirstTag, const FGameplayTag& SecondTag,
                                              const FGameplayTag& ResultTag) const
{
	FString FirstTagName = FirstTag.ToString();
	FString SecondTagName = SecondTag.ToString();
	
	if (SecondTagName < FirstTagName){
		Swap(FirstTagName, SecondTagName);
	}
	
	return FString::Printf(TEXT("%s|%s|%s"), *FirstTagName, *SecondTagName, *ResultTag.ToString());
}

FCPTagCodexDisplayData UCPTagCodexWidget::MakeTagDisplayData(const FGameplayTag& Tag,
	const TArray<FCPTagDefinitionRow*>& TagRows) const
{
	FCPTagCodexDisplayData DisplayData;
	DisplayData.Tag = Tag;
	DisplayData.Text = FText::FromString(TEXT("???"));
	
	for (const FCPTagDefinitionRow* TagRow : TagRows){
		if (TagRow && TagRow->Tag == Tag){
			DisplayData.Text = TagRow->DisplayName;
			DisplayData.Color = TagRow->LiquidColor01;
			break;
		}
	}
	
	return DisplayData;
}
