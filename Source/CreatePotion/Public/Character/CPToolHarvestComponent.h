#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "Resource/Harvest/CPToolHarvestTypes.h"
#include "CPToolHarvestComponent.generated.h"

class UCPHarvestComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;

USTRUCT(BlueprintType)
struct FCPToolHarvestEquipment
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ECPHarvestTool Tool = ECPHarvestTool::Axe;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMesh> Mesh;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Socket = TEXT("hand_r");
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UAnimMontage> Montage;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float Damage = 25.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
    float Reach = 200.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float RepeatInterval = 0.6f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FKey EquipKey = EKeys::F1;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CREATEPOTION_API UCPToolHarvestComponent : public UActorComponent
{
    GENERATED_BODY()
    
public:
    UCPToolHarvestComponent();
    
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
    
    UFUNCTION(BlueprintPure)
    bool HasEquippedTool() const { return EquippedIndex != INDEX_NONE; }
    
    UFUNCTION(BlueprintPure)
    bool IsSwinging() const { return MontageInstanceId != INDEX_NONE; }
    
    UFUNCTION(BlueprintCallable)
    void UnequipTool();
    
    // 타격 Notify 인스턴스 확인 후 대상에게 피해 1회 적용
    void ApplySwingHit(USkeletalMeshComponent* SourceMesh, int32 SourceInstanceId);
    
    // 장착한 도구로 지정 자원을 현재 사용할 수 있는지
    bool CanUseToolOn(const UCPHarvestComponent* Target) const;

    // 기존 이동 입력 이벤트에서 호출해 타격 전에 채집을 취소
    UFUNCTION(BlueprintCallable, Category="Tool|Harvest")
    void NotifyMovementInput(FVector2D Input);

    UPROPERTY(EditAnywhere, Category="Tool")
    TArray<FCPToolHarvestEquipment> Tools;

private:
    bool CanOperate() const;
    bool BindInputIfNeeded();
    void ReleaseInput();
    void SelectTool(int32 Index);
    void AttackPressed();
    void AttackReleased();
    void TryStartSwing();
    void HandleSwingBlendOut(UAnimMontage* Montage, bool bInterrupted, int32 InstanceId);
    void CancelSwing();
    void SetAttackMapping(bool bEnabled);
    
    // 이동 입력·가속·실제 이동 중 하나라도 있으면 정지 채집을 차단
    bool HasMovementInputOrMotion() const;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> ToolMesh;
    
    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> SelectContext;
    
    UPROPERTY(Transient)
    TObjectPtr<UInputMappingContext> AttackContext;
    
    UPROPERTY(Transient)
    TObjectPtr<UInputAction> AttackAction;
    
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInputAction>> SelectActions;
    
    TWeakObjectPtr<UEnhancedInputComponent> BoundInput;
    TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> BoundSubsystem;
    TWeakObjectPtr<APlayerController> BoundController;
    TWeakObjectPtr<USkeletalMeshComponent> SwingMesh;
    TWeakObjectPtr<UAnimInstance> SwingAnim;
    TWeakObjectPtr<UCPHarvestComponent> SwingTarget;
    
    // 풀 재사용으로 대상의 자원 수명이 바뀌었는지 판별
    uint32 SwingTargetRevision = 0;
    
    TArray<uint32> BindingHandles;
    int32 EquippedIndex = INDEX_NONE;
    int32 MontageInstanceId = INDEX_NONE;
    double NextSwingAt = 0.;
    double SwingDeadline = 0.;
    bool bAttackHeld = false;
    bool bRequireRelease = true;
    bool bHitConsumed = false;
    bool bAttackMappingAdded = false;
};