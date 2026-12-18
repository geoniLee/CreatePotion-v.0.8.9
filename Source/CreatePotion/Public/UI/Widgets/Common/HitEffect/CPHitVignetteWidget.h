// CPHitVignetteWidget.h

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPHitVignetteWidget.generated.h"

class UImage;
class UCPHealthComponent;

/**
 * 슬라임(Enemy)에게 피격 시 화면 모서리를 붉게 깜빡이는 연출. 모든 맵 공통 (ACPHUDBase에서 생성)
 */
UCLASS()
class CREATEPOTION_API UCPHitVignetteWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// 화면 전체를 덮는 비네트 이미지 (M_UI_HitVignette)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> IMG_HitVignette;

	// 피격 직후 최대 불투명도
	UPROPERTY(EditDefaultsOnly, Category = "HitEffect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PeakOpacity = 0.85f;

	// 최대치까지 올라가는 시간
	UPROPERTY(EditDefaultsOnly, Category = "HitEffect", meta = (ClampMin = "0.0", Units = "s"))
	float FadeInTime = 0.06f;

	// 사라지는 시간
	UPROPERTY(EditDefaultsOnly, Category = "HitEffect", meta = (ClampMin = "0.01", Units = "s"))
	float FadeOutTime = 0.5f;

private:
	// 리스폰 등으로 Pawn이 바뀌면 다시 연결
	void TryBindToPlayerHealth();
	void UnbindFromHealth();

	UFUNCTION()
	void HandleDamaged(float AppliedDamage, AActor* DamageCauser);

	UFUNCTION()
	void HandleDeath(AActor* DamageCauser);

	void StartFlash(const AActor* DamageCauser);
	void SetVignetteOpacity(float Opacity);

	TWeakObjectPtr<UCPHealthComponent> BoundHealth;
	TWeakObjectPtr<APawn> BoundPawn;

	// 0 미만이면 연출 없음
	float FlashElapsed = -1.f;
	float CurrentOpacity = 0.f;
};
