#pragma once
#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Interaction/CPInteractionSessionTypes.h"

class APlayerController;
class UCPInteractionComponent;

class FCPInteractionInputProcessor final : public IInputProcessor
{
public:
	explicit FCPInteractionInputProcessor(APlayerController* InController);
	
	virtual void Tick(float DeltaTime, FSlateApplication& SlateApp,
		TSharedRef<ICursor> Cursor) override;
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent&) override;
	virtual bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent&) override;
	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent&) override;
	virtual bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent&) override;
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication&, const FPointerEvent&) override;
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent&,
		const FPointerEvent*) override;

	bool IsViewportFocused() const;
	bool PickInteractionKey(const TArray<FKey>& MappedKeys, FKey& OutKey) const;
	bool BeginCapture(UCPInteractionComponent* Component, FKey Key);
	void EndCapture();
	void CancelCapture();
	bool HasOtherHeldKeys(FKey InteractionKey) const;
	bool IsHeld(FKey Key) const { return PhysicalDown.Contains(Key); }
	
private:
	bool AcceptsUser(uint32 UserIndex) const;
	bool Route(FKey Key, ECPInteractionInputType Type, bool bRepeat);
	
	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<UCPInteractionComponent> CapturedComponent;
	TSet<FKey> PhysicalDown;
	TSet<FKey> SuppressedUntilRelease;
	FKey LastPressedKey;
	FKey CapturedInteractionKey;
};