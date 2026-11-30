// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Widgets/Base/CPBaseUserWidget.h"
#include "CPQuestStampCardWidget.generated.h"

class UCanvasPanel;
class UImage;
class USoundBase;
class UTexture2D;

/**
 * NPC 도감 퀘스트 스탬프 카드
 * 원(스탬프 칸)을 위/아래 줄에 번갈아 배치하고 선으로 잇는다.
 * StampCount를 바꾸면 디자이너 미리보기도 바로 갱신된다.
 */
UCLASS()
class CREATEPOTION_API UCPQuestStampCardWidget : public UCPBaseUserWidget
{
	GENERATED_BODY()

public:
	// 칸 수와 완료(도장 찍힌) 수를 설정하고 카드를 다시 그린다. bAnimateNewest면 마지막 도장을 찍는 연출 재생
	UFUNCTION(BlueprintCallable, Category = "Codex|Stamp")
	void SetStampCount(int32 InStampCount, int32 InCompletedCount, bool bAnimateNewest = false);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void RebuildStamps();
	FVector2D GetCircleCenter(int32 Index) const;

public:
	// 스탬프 칸 수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|Stamp", meta = (ClampMin = "1", ClampMax = "8"))
	int32 StampCount = 4;

	// 도장이 찍힌 칸 수 (앞에서부터)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|Stamp", meta = (ClampMin = "0", ClampMax = "8"))
	int32 CompletedCount = 0;

	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Texture")
	TObjectPtr<UTexture2D> CircleTexture;

	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Texture")
	TObjectPtr<UTexture2D> LineTexture;

	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Texture")
	TObjectPtr<UTexture2D> StampTexture;

	// StampCanvas 기준 카드 크기
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Layout")
	FVector2D CardSize = FVector2D(636.f, 410.f);

	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Layout")
	FVector2D CircleSize = FVector2D(100.f, 100.f);

	// 원 대비 도장 크기 비율
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Layout", meta = (ClampMin = "0.1"))
	float StampScale = 0.9f;

	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Layout")
	float LineThickness = 4.f;

	// 카드 좌우 끝에서 첫/마지막 원 중심까지 거리
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Layout")
	float HorizontalPadding = 110.f;

	// 위 줄과 아래 줄 중심 사이의 세로 거리
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Layout")
	float RowOffsetY = 110.f;

	// 페이지가 보인 뒤 도장이 찍히기까지 대기 시간
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Anim", meta = (ClampMin = "0"))
	float StampAnimDelay = 0.4f;

	// 도장이 내려찍히는 시간
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Anim", meta = (ClampMin = "0.01"))
	float StampAnimDuration = 0.25f;

	// 찍힌 뒤 살짝 튕기는 시간
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Anim", meta = (ClampMin = "0.01"))
	float StampBounceDuration = 0.12f;

	// 시작 크기 배율
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Anim", meta = (ClampMin = "1"))
	float StampStartScale = 2.5f;

	// 시작 회전 각도 (찍히면 0으로)
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Anim")
	float StampStartAngle = -15.f;

	// 찍히는 순간 재생할 소리
	UPROPERTY(EditAnywhere, Category = "Codex|Stamp|Anim")
	TObjectPtr<USoundBase> StampSound;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> StampCanvas;

	// 마지막으로 만든 도장 이미지 (애니메이션 대상)
	UPROPERTY(Transient)
	TObjectPtr<UImage> NewestStamp;

	UPROPERTY(Transient)
	TObjectPtr<UImage> AnimatingStamp;

	float StampAnimElapsed = 0.f;
	bool bStampImpactPlayed = false;
};
