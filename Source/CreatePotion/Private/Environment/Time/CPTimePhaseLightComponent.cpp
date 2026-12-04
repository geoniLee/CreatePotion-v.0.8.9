#include "Environment/Time/CPTimePhaseLightComponent.h"

#include "Components/PrimitiveComponent.h"

UCPTimePhaseLightComponent::UCPTimePhaseLightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 하늘이 밤인 구간(게임 시계 12:00 ~ 23:59)에 켜기
	OnPhases = { ECPTimePhase::Night, ECPTimePhase::Dawn };
}

void UCPTimePhaseLightComponent::BeginPlay()
{
	Super::BeginPlay();

	// 소유 BP의 BeginPlay가 라이트 밝기(CPD)를 넣은 뒤에 읽도록 다음 틱에 초기화
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &UCPTimePhaseLightComponent::InitializeLights);
	}
}

void UCPTimePhaseLightComponent::InitializeLights()
{
	CacheLights();
	if (Lights.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: '%s' 컴포넌트의 Custom Primitive Data[%d]를 찾지 못했습니다."),
			*GetNameSafe(GetOwner()), *LightComponentName.ToString(), PowerDataIndex);
		return;
	}

	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	TimeSubsystem = GI ? GI->GetSubsystem<UCPTimeSubsystem>() : nullptr;
	if (!TimeSubsystem) return;

	HandleTimePhaseChanged(TimeSubsystem->GetCurrentPhase());
	TimeSubsystem->OnTimePhaseChanged.AddDynamic(this, &UCPTimePhaseLightComponent::HandleTimePhaseChanged);
}

void UCPTimePhaseLightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeSubsystem)
	{
		TimeSubsystem->OnTimePhaseChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UCPTimePhaseLightComponent::CacheLights()
{
	Lights.Reset();

	const AActor* Owner = GetOwner();
	if (!Owner) return;

	TArray<UPrimitiveComponent*> Primitives;
	Owner->GetComponents(Primitives);

	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive->GetFName() != LightComponentName) continue;

		const TArray<float>& Data = Primitive->GetCustomPrimitiveData().Data;
		if (Data.IsValidIndex(PowerDataIndex))
		{
			Lights.Emplace(Primitive, Data[PowerDataIndex]);
		}
	}
}

void UCPTimePhaseLightComponent::HandleTimePhaseChanged(ECPTimePhase Phase)
{
	const bool bOn = OnPhases.Contains(Phase);

	for (const TPair<TWeakObjectPtr<UPrimitiveComponent>, float>& Light : Lights)
	{
		if (UPrimitiveComponent* Primitive = Light.Key.Get())
		{
			Primitive->SetCustomPrimitiveDataFloat(PowerDataIndex, bOn ? Light.Value : 0.f);
		}
	}
}
