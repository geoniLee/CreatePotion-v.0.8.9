// CPPotionEffectTimerWidget.h

#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpec.h"
#include "GameplayTagContainer.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPPotionEffectTimerWidget.generated.h"

class UAbilitySystemComponent;
class UCPPotionEffectTimerRowWidget;
class UGameplayAbility;
class UVerticalBox;
struct FAbilityEndedData;

/**
 * 플레이어에게 적용 중인 지속형 포션 효과의 남은 시간 목록. 모든 맵 공통 (ACPHUDBase에서 생성)
 * 플레이어 ASC의 Ability 시작/종료를 감지하며, 맵 이동에서 복원된 효과는 실제 타이머를 읽어 표시한다.
 */
UCLASS()
class CREATEPOTION_API UCPPotionEffectTimerWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

public:
	UCPPotionEffectTimerWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 이 AssetTag를 가진 GA만 표시
	UPROPERTY(EditDefaultsOnly, Category = "PotionEffect")
	FGameplayTag PotionReactionAbilityTag;

	// GA에서 지속시간(초)으로 읽을 float 프로퍼티 이름. 앞에서부터 처음 찾은 것을 사용
	UPROPERTY(EditDefaultsOnly, Category = "PotionEffect")
	TArray<FName> DurationPropertyNames;

	UPROPERTY(EditDefaultsOnly, Category = "PotionEffect")
	TSubclassOf<UCPPotionEffectTimerRowWidget> RowWidgetClass;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_EffectTimers;

private:
	// 소유 Pawn이 바뀌거나 아직 없으면 다시 연결
	void TryBindToPlayerASC();
	void UnbindFromASC();

	void HandleAbilityActivated(UGameplayAbility* Ability);
	void HandleAbilityEnded(const FAbilityEndedData& EndedData);
	void AddEffectRow(UGameplayAbility& Ability, float Duration, float Remaining);

	// 지속시간 프로퍼티가 없으면 0
	float FindAbilityDuration(const UGameplayAbility* Ability) const;
	// 표시 이름/색 조회용 Potion.Effect.* 태그
	FGameplayTag FindPotionEffectTag(const UGameplayAbility* Ability) const;

	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;
	TWeakObjectPtr<APawn> BoundPawn;
	FDelegateHandle ActivatedHandle;
	FDelegateHandle EndedHandle;

	UPROPERTY(Transient)
	TMap<FGameplayAbilitySpecHandle, TObjectPtr<UCPPotionEffectTimerRowWidget>> ActiveRows;
};
