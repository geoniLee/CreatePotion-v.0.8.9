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

// 한 번의 도구 사용 진행 표시가 시작되었음을 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCPToolUseStarted);
// 실제 타격까지의 표시 진행률을 전달
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCPToolUseProgress, float, Progress);
// 이번 사용에서 실제 피해가 적용되었는지와 함께 진행 표시를 종료
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCPToolUseFinished, bool, bApplied);

// 도구 한 레벨의 외형과 데미지
USTRUCT(BlueprintType)
struct FCPToolHarvestLevel
{
    GENERATED_BODY()

    // 이 레벨에서 손에 드는 메시
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMesh> Mesh;

    // 이 레벨의 타격당 기본 데미지
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float Damage = 25.f;
    
    // 도구 칸과 상세 팝업에 표시할 이 레벨의 아이콘
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UTexture2D> Icon;

    // 도구 칸과 상세 팝업에 표시할 이 레벨의 이름
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText DisplayName;

    // 상세 팝업에 표시할 이 레벨의 설명
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(MultiLine="true"))
    FText Description;
};

USTRUCT(BlueprintType)
struct FCPToolHarvestEquipment
{
    GENERATED_BODY()
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    ECPHarvestTool Tool = ECPHarvestTool::Axe;
    
    // 레벨별 외형·데미지(0번이 레벨 1, 개수가 최대 레벨)
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<FCPToolHarvestLevel> Levels;
    
    // 새 게임에서 이 도구의 시작 레벨(0은 미해금)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0"))
    int32 StartLevel = 0;
    
    // 해금 조건 퀘스트
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName UnlockQuestID = NAME_None;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName Socket = TEXT("hand_r");
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UAnimMontage> Montage;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="1"))
    float Reach = 200.f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(ClampMin="0.01"))
    float RepeatInterval = 0.6f;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FKey EquipKey = EKeys::F1;
    
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TObjectPtr<UTexture2D> EquipKeyIcon;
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
    
    // F 상호작용으로 전달된 자원을 대상으로 도구 사용을 시작
    bool BeginToolInteraction(UCPHarvestComponent* Target);
    
    // F 해제 시 현재 한 번의 사용은 유지하고 반복 의도만 해제
    void ReleaseToolInteraction();
    
    // 차단·종료 등 외부 요청으로 현재 사용과 반복을 취소
    void CancelToolInteraction();

    // WBP가 재연결될 때 현재 타격 진행률을 읽을 수 있게 함
    UFUNCTION(BlueprintPure, Category="Tool|Progress")
    float GetUseProgress() const;
    
    // 현재 사용의 진행 표시가 활성 상태인지 반환
    UFUNCTION(BlueprintPure, Category="Tool|Progress")
    bool IsUseProgressActive() const { return bUseProgressActive; }

    // 도구 사용의 진행 표시를 시작
    UPROPERTY(BlueprintAssignable, Category="Tool|Progress")
    FCPToolUseStarted OnToolUseStarted;
    
    // 타격까지의 진행률을 갱신
    UPROPERTY(BlueprintAssignable, Category="Tool|Progress")
    FCPToolUseProgress OnToolUseProgress;
    
    // 정상 타격 또는 취소로 진행 표시를 끝냄
    UPROPERTY(BlueprintAssignable, Category="Tool|Progress")
    FCPToolUseFinished OnToolUseFinished;
    
    // 장착한 도구로 지정 자원을 현재 사용할 수 있는지
    bool CanUseToolOn(const UCPHarvestComponent* Target) const;

    // 기존 이동 입력 이벤트에서 호출해 타격 전에 채집을 취소
    UFUNCTION(BlueprintCallable, Category="Tool|Harvest")
    void NotifyMovementInput(FVector2D Input);
    
    // Tools[Index] 도구의 UI 표시 정보(해당 도구가 없으면 Tool이 None)
    UFUNCTION(BlueprintPure, Category="Tool|UI")
    FCPToolSlotInfo GetToolSlotInfo(int32 Index) const;
    
    // 인벤토리 도구 칸 클릭용: Tools[Index]를 장착하거나, 이미 장착 중이면 해제
    UFUNCTION(BlueprintCallable, Category="Tool|UI")
    void ToggleToolFromUI(int32 Index);

    UPROPERTY(EditAnywhere, Category="Tool")
    TArray<FCPToolHarvestEquipment> Tools;

private:
    // 사용가능한지
    bool CanOperate() const;
    
    // 입력 상태와 무관하게 도구를 손에 들 수 있는 소유자 상태인지(생존, 상호작용 중 아님, 손이 비어 있음)
    bool CanHoldTool() const;
    
    bool BindInputIfNeeded();
    void ReleaseInput();
    
    // 도구 선택
    void SelectTool(int32 Index);
    
    // 설정을 검사한 뒤 Tools[Index]를 장착하거나, 이미 장착 중이면 해제(키·UI 공통)
    void ToggleEquip(int32 Index);
    
    bool TryStartSwing(UCPHarvestComponent* Target);
    void HandleSwingBlendOut(UAnimMontage* Montage, bool bInterrupted, int32 InstanceId);
    void CancelSwing();
    
    // 몽타주에 직접 배치된 유일한 도구 타격 Notify 시각을 찾음
    bool FindHitNotifyTime(const UAnimMontage* Montage, float& OutTime) const;
    
    // 진행 표시를 한 번만 종료하고 실제 피해 적용 여부를 알림
    void EndUseProgress(bool bApplied);
    
    // 이동 입력·가속·실제 이동 중 하나라도 있으면 정지 채집을 차단
    bool HasMovementInputOrMotion() const;
    
    // 도구를 붙일 메시 선택: 소켓이 있는 보이는 메시 우선, 없으면 기본 메시
    USkeletalMeshComponent* FindToolAttachMesh(FName Socket) const;
    
    // 몽타주를 재생할 메시 선택: 몽타주와 스켈레톤이 같은 보이는 메시 우선, 없으면 기본 메시
    USkeletalMeshComponent* FindMontagePlayMesh(const UAnimMontage* Montage) const;
    
    // Tools[Index] 도구의 현재 레벨(0은 미해금, 설정된 레벨 수를 넘지 않음)
    int32 GetLevelOf(int32 Index) const;

    // Tools[Index] 도구의 현재 레벨 설정(미해금이면 nullptr)
    const FCPToolHarvestLevel* FindLevelData(int32 Index) const;

    // 도구 레벨이 바뀌면 장착 중인 도구의 메시를 맞추거나 해제
    void HandleToolLevelChanged(ECPHarvestTool Tool, int32 NewLevel);
    
    // 퀘스트가 완료 상태로 바뀌면 해금 조건을 다시 확인
    UFUNCTION()
    void HandleQuestUpdated(FName QuestID, EQuestState NewState);

    // 해금 퀘스트를 완료한 미해금 도구를 레벨 1로 올림
    void UnlockToolsByCompletedQuests();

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
    
    // 도구 레벨 변경 알림의 구독 핸들
    FDelegateHandle ToolLevelChangedHandle;
    
    TArray<uint32> BindingHandles;
    int32 EquippedIndex = INDEX_NONE;
    int32 MontageInstanceId = INDEX_NONE;
    double NextSwingAt = 0.;
    double SwingDeadline = 0.;
    
    // 이번 몽타주 인스턴스의 실제 타격 Notify 시각
    float SwingHitTime = 0.f;
    
    // 몽타주 후반부와 별개로 진행 바의 활성 수명을 관리
    bool bUseProgressActive = false;
    
    bool bAttackHeld = false;
    bool bRequireRelease = true;
    bool bHitConsumed = false;
};