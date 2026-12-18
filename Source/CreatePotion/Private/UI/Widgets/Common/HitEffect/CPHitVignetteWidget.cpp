// CPHitVignetteWidget.cpp

#include "UI/Widgets/Common/HitEffect/CPHitVignetteWidget.h"

#include "Character/CPHealthComponent.h"
#include "Character/Enemy/CPEnemyCharacter.h"
#include "Components/Image.h"
#include "GameFramework/Pawn.h"

void UCPHitVignetteWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// 입력을 막지 않는 오버레이
	SetVisibility(ESlateVisibility::HitTestInvisible);
	SetVignetteOpacity(0.f);
	TryBindToPlayerHealth();
}

void UCPHitVignetteWidget::NativeDestruct()
{
	UnbindFromHealth();
	Super::NativeDestruct();
}

void UCPHitVignetteWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// HUD 생성 시점에 Pawn이 아직 없거나, 리스폰으로 Pawn이 바뀌는 경우 대응
	if (GetOwningPlayerPawn() != BoundPawn.Get() || !BoundHealth.IsValid())
	{
		TryBindToPlayerHealth();
	}

	if (FlashElapsed < 0.f) return;

	FlashElapsed += InDeltaTime;
	float Alpha;
	if (FlashElapsed < FadeInTime)
	{
		Alpha = FlashElapsed / FadeInTime;
	}
	else
	{
		const float OutRatio = (FlashElapsed - FadeInTime) / FMath::Max(FadeOutTime, KINDA_SMALL_NUMBER);
		Alpha = 1.f - FMath::InterpEaseIn(0.f, 1.f, FMath::Clamp(OutRatio, 0.f, 1.f), 2.f);
		if (OutRatio >= 1.f)
		{
			FlashElapsed = -1.f;
			Alpha = 0.f;
		}
	}
	SetVignetteOpacity(Alpha * PeakOpacity);
}

void UCPHitVignetteWidget::TryBindToPlayerHealth()
{
	APawn* Pawn = GetOwningPlayerPawn();
	UCPHealthComponent* Health = Pawn ? Pawn->FindComponentByClass<UCPHealthComponent>() : nullptr;
	if (Pawn == BoundPawn.Get() && Health == BoundHealth.Get()) return;

	UnbindFromHealth();
	BoundPawn = Pawn;
	if (!Health) return;

	BoundHealth = Health;
	Health->OnDamaged.AddUniqueDynamic(this, &UCPHitVignetteWidget::HandleDamaged);
	Health->OnDeath.AddUniqueDynamic(this, &UCPHitVignetteWidget::HandleDeath);
}

void UCPHitVignetteWidget::UnbindFromHealth()
{
	if (UCPHealthComponent* Health = BoundHealth.Get())
	{
		Health->OnDamaged.RemoveDynamic(this, &UCPHitVignetteWidget::HandleDamaged);
		Health->OnDeath.RemoveDynamic(this, &UCPHitVignetteWidget::HandleDeath);
	}
	BoundHealth.Reset();
	BoundPawn.Reset();
}

void UCPHitVignetteWidget::HandleDamaged(float AppliedDamage, AActor* DamageCauser)
{
	StartFlash(DamageCauser);
}

void UCPHitVignetteWidget::HandleDeath(AActor* DamageCauser)
{
	// 마지막 일격은 OnDamaged 없이 OnDeath만 오므로 함께 처리
	StartFlash(DamageCauser);
}

void UCPHitVignetteWidget::StartFlash(const AActor* DamageCauser)
{
	// 슬라임(Enemy) 공격만 연출
	if (!Cast<ACPEnemyCharacter>(DamageCauser)) return;

	// 연출 도중 다시 맞으면 현재 밝기에서 이어서 올라간다
	const float CurrentRatio = PeakOpacity > 0.f ? CurrentOpacity / PeakOpacity : 0.f;
	FlashElapsed = FadeInTime * FMath::Clamp(CurrentRatio, 0.f, 1.f);
}

void UCPHitVignetteWidget::SetVignetteOpacity(float Opacity)
{
	CurrentOpacity = Opacity;
	if (IMG_HitVignette)
	{
		IMG_HitVignette->SetRenderOpacity(Opacity);
	}
}
