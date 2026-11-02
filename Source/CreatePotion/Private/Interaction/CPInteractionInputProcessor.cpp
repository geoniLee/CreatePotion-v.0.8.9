#include "Interaction/CPInteractionInputProcessor.h"
#include "Character/CPInteractionComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "UnrealClient.h"

FCPInteractionInputProcessor::FCPInteractionInputProcessor(APlayerController* InController)
    : Controller(InController) {}

bool FCPInteractionInputProcessor::IsViewportFocused() const
{
    const APlayerController* PC = Controller.Get();
    
    if (!PC || !PC->IsLocalPlayerController() || !FSlateApplication::IsInitialized()
        || !FSlateApplication::Get().IsActive()) return false;
    
    const UWorld* World = PC->GetWorld();
    const UGameViewportClient* Client = World ? World->GetGameViewport() : nullptr;
    
    return Client && Client->Viewport
        && Client->Viewport->HasFocus();
}

bool FCPInteractionInputProcessor::AcceptsUser(uint32 UserIndex) const
{
    const APlayerController* PC = Controller.Get();
    const ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
    
    if (!Player || !IsViewportFocused()) return false;
    
    const TSharedPtr<const FSlateUser> User = Player->GetSlateUser();
    
    return User.IsValid() && User->GetUserIndex() == static_cast<int32>(UserIndex);
}

void FCPInteractionInputProcessor::Tick(float DeltaTime, FSlateApplication& SlateApp,
    TSharedRef<ICursor> Cursor)
{
    APlayerController* PC = Controller.Get();
    UCPInteractionComponent* Captured = CapturedComponent.Get();
    
    if (!IsViewportFocused())
    {
        CancelCapture();
        PhysicalDown.Reset();
        SuppressedUntilRelease.Reset();
        LastPressedKey = FKey();
        
        return;
    }
    
    if (Captured && (!PC || PC->GetPawn() != Captured->GetOwner()
        || !PC->GetWorld() || PC->GetWorld()->IsPaused())) CancelCapture();
}

bool FCPInteractionInputProcessor::PickInteractionKey(const TArray<FKey>& MappedKeys,
    FKey& OutKey) const
{
    OutKey = FKey();
    
    if (MappedKeys.Contains(LastPressedKey) && PhysicalDown.Contains(LastPressedKey)
        && !LastPressedKey.IsAnalog() && !LastPressedKey.IsGamepadKey()
        && LastPressedKey != EKeys::Escape)
    {
        OutKey = LastPressedKey;
        return true;
    }
    
    for (const FKey& Key : MappedKeys)
    {
        if (Key.IsAnalog() || Key.IsGamepadKey() || Key == EKeys::Escape
            || !PhysicalDown.Contains(Key)) continue;
        
        if (OutKey.IsValid()) return false; // 동시에 여러 후보면 추측하지 않음
        OutKey = Key;
    }
    
    return OutKey.IsValid();
}

bool FCPInteractionInputProcessor::BeginCapture(UCPInteractionComponent* Component, FKey Key)
{
    if (!IsValid(Component) || !IsViewportFocused()
        || CapturedComponent.IsValid() || !PhysicalDown.Contains(Key)) return false;
    
    APlayerController* PC = Controller.Get();
    TArray<FKey> AllKeys;
    EKeys::GetAllKeys(AllKeys);
    
    for (const FKey& Candidate : AllKeys)
    {
        if (Candidate.IsValid() && Candidate != EKeys::AnyKey
            && Candidate != EKeys::MouseScrollUp && Candidate != EKeys::MouseScrollDown
            && !Candidate.IsAnalog() && !Candidate.IsGamepadKey()
            && PC->IsInputKeyDown(Candidate)) PhysicalDown.Add(Candidate);
    }
    
    CapturedComponent = Component;
    CapturedInteractionKey = Key;
    
    for (const FKey& Held : PhysicalDown) SuppressedUntilRelease.Add(Held);
    
    return true;
}

void FCPInteractionInputProcessor::EndCapture()
{
    CapturedComponent.Reset();
    CapturedInteractionKey = FKey();
    // 소비한 down의 repeat/up은 해제까지 계속 소비한다.
}

void FCPInteractionInputProcessor::CancelCapture()
{
    if (UCPInteractionComponent* Component = CapturedComponent.Get())
        Component->CancelCustomSession(ECPInteractionEndReason::Interrupted);
    
    EndCapture();
}

bool FCPInteractionInputProcessor::HasOtherHeldKeys(FKey InteractionKey) const
{
    for (const FKey& Key : PhysicalDown)
        if (Key != InteractionKey) return true;
    
    return false;
}

bool FCPInteractionInputProcessor::Route(FKey Key, ECPInteractionInputType Type,
    bool bRepeat)
{
    const bool bWasDown = PhysicalDown.Contains(Key);
    
    if (Type == ECPInteractionInputType::Pressed)
    {
        PhysicalDown.Add(Key);
        if (!bRepeat && !bWasDown) LastPressedKey = Key;
    }
    
    else if (Type == ECPInteractionInputType::Released)
    {
        PhysicalDown.Remove(Key);
    }

    const bool bSuppressed = SuppressedUntilRelease.Contains(Key);
    UCPInteractionComponent* Component = CapturedComponent.Get();
    
    if (Type == ECPInteractionInputType::Released) SuppressedUntilRelease.Remove(Key);
    
    if (!Component)
    {
        if (bSuppressed) return true;
        
        // 시작 입력도 기존 IA보다 먼저 소비하여 같은 키의 장착/사용을 막는다.
        APlayerController* PC = Controller.Get();
        APawn* Pawn = PC ? PC->GetPawn() : nullptr;
        UCPInteractionComponent* Interaction = Pawn
            ? Pawn->FindComponentByClass<UCPInteractionComponent>() : nullptr;
        
        if (Interaction && Type == ECPInteractionInputType::Pressed && !bRepeat && !bWasDown
            && Interaction->TryStartCustomSessionFromKey(Key))
        {
            SuppressedUntilRelease.Add(Key);
            
            return true;
        }
        
        return false;
    }

    if (Type == ECPInteractionInputType::Pressed) SuppressedUntilRelease.Add(Key);
    
    FCPInteractionInput Input;
    Input.Key = Key;
    Input.Type = Type;
    Input.bIsRepeated = bRepeat || (Type == ECPInteractionInputType::Pressed && bWasDown);
    Input.bIsInteractionKey = Key == CapturedInteractionKey;
    Component->RouteCustomSessionInput(Input);
    
    return true; // 호출 중 성공/실패로 Capture가 끝나도 원래 입력은 소비
}

bool FCPInteractionInputProcessor::HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event)
{
    return AcceptsUser(Event.GetUserIndex())
        ? Route(Event.GetKey(), ECPInteractionInputType::Pressed, Event.IsRepeat()) : false;
}

bool FCPInteractionInputProcessor::HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& Event)
{
    return AcceptsUser(Event.GetUserIndex())
        ? Route(Event.GetKey(), ECPInteractionInputType::Released, false) : false;
}

bool FCPInteractionInputProcessor::HandleMouseButtonDownEvent(FSlateApplication&,
    const FPointerEvent& Event)
{
    return AcceptsUser(Event.GetUserIndex())
        ? Route(Event.GetEffectingButton(), ECPInteractionInputType::Pressed, false) : false;
}

bool FCPInteractionInputProcessor::HandleMouseButtonUpEvent(FSlateApplication&,
    const FPointerEvent& Event)
{
    return AcceptsUser(Event.GetUserIndex())
        ? Route(Event.GetEffectingButton(), ECPInteractionInputType::Released, false) : false;
}

bool FCPInteractionInputProcessor::HandleMouseButtonDoubleClickEvent(FSlateApplication& App,
    const FPointerEvent& Event)
{
    return HandleMouseButtonDownEvent(App, Event);
}

bool FCPInteractionInputProcessor::HandleMouseWheelOrGestureEvent(FSlateApplication&,
    const FPointerEvent& Event, const FPointerEvent* Gesture)
{
    if (!AcceptsUser(Event.GetUserIndex()) || Event.GetWheelDelta() == 0.f) return false;
    
    return Route(Event.GetWheelDelta() > 0.f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown,
        ECPInteractionInputType::Wheel, false);
}