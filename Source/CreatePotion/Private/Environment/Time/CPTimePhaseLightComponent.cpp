#include "Environment/Time/CPTimePhaseLightComponent.h"

#include "Components/PrimitiveComponent.h"

UCPTimePhaseLightComponent::UCPTimePhaseLightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 밤(18:00 ~ 05:59)에 켜기
	OnPhases = { ECPTimePhase::Dawn, ECPTimePhase::Morning };
}

void UCPTimePhaseLightComponent::BeginPlay()
{
	Super::BeginPlay();

	CacheLights();
	if (Lights.IsEmpty()) return;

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
