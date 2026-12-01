#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPIcePlatform.generated.h"

class UStaticMeshComponent;

// Freeze 포션이 물에서 터진 자리에 잠시 생기는 얼음 발판. 수명이 끝나면 사라진다.
UCLASS()
class CREATEPOTION_API ACPIcePlatform : public AActor
{
	GENERATED_BODY()

public:
	ACPIcePlatform();

protected:
	// 올라설 수 있는 발판 메시. 액터 원점이 수면이고 윗면이 조금 위로 나온다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ice")
	TObjectPtr<UStaticMeshComponent> PlatformMesh;
};
