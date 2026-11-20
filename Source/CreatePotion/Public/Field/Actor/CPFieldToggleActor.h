#pragma once

#include "CoreMinimal.h"
#include "Field/Actor/CPBaseFieldActor.h"
#include "CPFieldToggleActor.generated.h"

class USceneComponent;
class ACPFieldToggleActor;

// 필드 액터의 켜짐/꺼짐이 바뀌었을 때 문 같은 다른 액터에 알리는 델리게이트
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCPFieldActiveChanged, ACPFieldToggleActor*, bool);

// 켜짐/꺼짐에 따라 바뀌는 컴포넌트 하나와 배치할 때의 원래 값
struct FCPFieldToggleComponent
{
	// 대상 컴포넌트
	TWeakObjectPtr<USceneComponent> Component;

	// 원래 상대 스케일
	FVector OriginalScale = FVector::OneVector;

	// 원래 충돌 설정
	ECollisionEnabled::Type OriginalCollision = ECollisionEnabled::NoCollision;

	// 원래 표시 여부
	bool bOriginalVisible = true;
};

// 정해진 포션을 맞으면 일정 시간 켜진 모양으로 바뀌는 필드 액터. 덩굴콩 다리, 끈끈이 다리, 얼어붙는 폭포에 쓴다.
UCLASS()
class CREATEPOTION_API ACPFieldToggleActor : public ACPBaseFieldActor
{
	GENERATED_BODY()

public:
	ACPFieldToggleActor();

	virtual void Tick(float DeltaSeconds) override;

	// ActivateTags의 포션이면 켜고(켜져 있으면 시간만 다시 채움), DeactivateTags의 포션이면 끈다.
	virtual bool ExecutePotionReaction(const FGameplayTag& EventTag, AActor* InstigatorActor = nullptr) override;

	// 지금 켜진 상태인지 돌려준다.
	UFUNCTION(BlueprintPure, Category = "Toggle")
	bool IsFieldActive() const { return bFieldActive; }

	// 켜짐/꺼짐이 바뀔 때마다 알린다. 문이 스위치의 상태를 따라가는 데 쓴다.
	FOnCPFieldActiveChanged OnFieldActiveChangedNative;

protected:
	virtual void BeginPlay() override;

	// 켜짐/꺼짐이 바뀐 직후 부른다. 파생 클래스가 추가 동작을 넣는 자리다.
	virtual void HandleFieldActiveChanged(bool bNowActive);

	// 켜짐/꺼짐이 바뀐 직후 부른다. 이펙트 같은 추가 연출을 Blueprint에서 붙인다.
	UFUNCTION(BlueprintImplementableEvent, Category = "Toggle")
	void OnFieldActiveChanged(bool bNowActive);

	// 켜짐/꺼짐을 바꾸고 컴포넌트 교체·소리·전환을 시작한다. 값이 같으면 아무 일도 하지 않는다.
	void SetFieldActive(bool bNewActive);

private:
	// 지속 시간이 끝났을 때 끈다.
	void HandleActiveExpired();

	// 꺼지는 전환이 끝난 뒤 컴포넌트를 꺼진 상태로 되돌린다.
	void FinishDeactivation();

	// 컴포넌트 태그로 대상 컴포넌트를 모으고 원래 값을 기억한다.
	void CacheToggleComponents();

	// 컴포넌트 하나의 표시와 충돌을 켜거나 끈다.
	void SetComponentEnabled(const FCPFieldToggleComponent& Entry, bool bEnabled) const;

	// FieldScaled 컴포넌트에 현재 전환 정도에 맞는 스케일을 넣는다.
	void ApplyScale(float Alpha) const;

protected:
	// 이 액터를 켜는 포션 효과 태그
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Toggle", meta = (Categories = "Potion.Effect"))
	FGameplayTagContainer ActivateTags;

	// 켜진 상태를 즉시 끝내는 포션 효과 태그
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Toggle", meta = (Categories = "Potion.Effect"))
	FGameplayTagContainer DeactivateTags;

	// 켜져 있는 시간. 0이면 DeactivateTags의 포션을 맞을 때까지 켜져 있다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toggle", meta = (ClampMin = "0.0", Units = "s"))
	float ActiveDuration = 20.f;

	// 켜진 모양으로 바뀌는 데 걸리는 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Toggle", meta = (ClampMin = "0.0", Units = "s"))
	float ActivateDuration = 0.8f;

	// 꺼진 모양으로 돌아가는 데 걸리는 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Toggle", meta = (ClampMin = "0.0", Units = "s"))
	float DeactivateDuration = 0.8f;

	// FieldScaled 컴포넌트가 켜진 상태에서 갖는 스케일 배수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Toggle")
	FVector ActiveScaleMultiplier = FVector::OneVector;

private:
	// 켜진 동안에만 보이고 막는 컴포넌트
	TArray<FCPFieldToggleComponent> ActiveOnlyComponents;

	// 꺼진 동안에만 보이고 막는 컴포넌트
	TArray<FCPFieldToggleComponent> InactiveOnlyComponents;

	// 켜지면 스케일이 바뀌는 컴포넌트
	TArray<FCPFieldToggleComponent> ScaledComponents;

	// 지속 시간 타이머
	FTimerHandle ActiveTimerHandle;

	// 켜진 상태인지 여부
	bool bFieldActive = false;

	// 전환 정도. 0은 꺼진 모양, 1은 켜진 모양
	float ActiveAlpha = 0.f;
};
