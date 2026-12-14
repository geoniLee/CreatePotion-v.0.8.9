// Fill out your copyright notice in the Description page of Project Settings.


#include "GameInstance/Subsystem/CPCauldronSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Lab/Component/Interact/CPCauldronComponent.h"
#include "Settings/CPUISettings.h"
#include "UI/Widgets/Common/Notification/CPCommonNotificationWidget.h"

void UCPCauldronSubsystem::RegisterCauldron(UCPCauldronComponent* InCauldronComponent)
{
	if (!IsValid(InCauldronComponent)) return;
	
	ActiveCauldronComponent = InCauldronComponent;
	if (bHasCauldronData){
		InCauldronComponent->LoadSaveData(CauldronData);
	}
}

void UCPCauldronSubsystem::UnRegisterCauldron(UCPCauldronComponent* InCauldronComponent)
{
	if (!IsValid(InCauldronComponent) || ActiveCauldronComponent.Get() != InCauldronComponent) return;
	
	CauldronData = InCauldronComponent->GetSaveData();
	bHasCauldronData = true;
	
	ActiveCauldronComponent.Reset();
}

FCPCauldronSaveData UCPCauldronSubsystem::GetSaveData()
{
	if (ActiveCauldronComponent.IsValid()){
		CauldronData = ActiveCauldronComponent->GetSaveData();
		bHasCauldronData = true;
	}
	
	return CauldronData;
}

void UCPCauldronSubsystem::LoadSaveData(const FCPCauldronSaveData& InSaveData)
{
	CauldronData = InSaveData;
	bHasCauldronData = true;
	
	ActiveCauldronComponent.Reset();
}

void UCPCauldronSubsystem::ResetData()
{
	CauldronData = FCPCauldronSaveData{};
	ActiveCauldronComponent.Reset();
	bHasCauldronData = false;
}

void UCPCauldronSubsystem::IncreaseSlot()
{
	if (CauldronData.SlotCount == INDEX_NONE){
		CauldronData.SlotCount = 3;
	}else{
		CauldronData.SlotCount++;	
	}
	
	APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();
	if (!PlayerController) return;
	
	const UCPUISettings* UISettings = GetDefault<UCPUISettings>();
	const TSubclassOf<UUserWidget> WidgetClass = UISettings->NotificationWidgetClass.LoadSynchronous();
	if (!WidgetClass) return;
	
	UCPCommonNotificationWidget* NotificationWidget = CreateWidget<UCPCommonNotificationWidget>(PlayerController, WidgetClass);
	if (!NotificationWidget) return;

	NotificationWidget->SetNotificationText(NSLOCTEXT("Notice", "CauldronSlotIncreased", "가마솥에 재료를 하나 더 넣을 수 있습니다."));
	NotificationWidget->SetInputPrompt(ECPNotificationPrompt::None);
	NotificationWidget->AddToViewport();
}
