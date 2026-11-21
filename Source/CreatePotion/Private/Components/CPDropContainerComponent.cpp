// CPDropContainerComponent.cpp

#include "Components/CPDropContainerComponent.h"

#include "Components/CPInventoryComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Lab/Actor/CPThrowablePropBase.h"

UCPDropContainerComponent::UCPDropContainerComponent()
{
	ContainerType = EContainerType::Slot1D;
	MaxSlots = 1;
	ContainerUIClass = nullptr;
	TargetContext = EUITargetContext::Drop;
}

void UCPDropContainerComponent::SpawnDroppedProp(UCPForageableItemData* ItemData, int32 Count, AActor* NearActor,
	const TArray<FGameplayTag>& EffectTags)
{
	if (!ItemData || !NearActor || Count <= 0) return;
	
	TSubclassOf<ACPThrowablePropBase> PropClass = ItemData->AlchemyPropClass.LoadSynchronous();
	if (!PropClass) return;
	
	UWorld* World = NearActor->GetWorld();
	if (!World) return;
	
	FVector BaseLocation = NearActor->GetActorLocation() + NearActor->GetActorForwardVector() * 100.f;
	bool bPlayedDropSound = false;
	
	for (int32 i = 0; i < Count; ++i){
		FVector SpawnLocation = BaseLocation + 
			FVector(FMath::RandRange(-50.f, 50.f), FMath::RandRange(-50.f, 50.f), 10.f);
		if (ACPThrowablePropBase* SpawnProp = World->SpawnActor<ACPThrowablePropBase>(PropClass, SpawnLocation, FRotator::ZeroRotator)){
			SpawnProp->InitializeFromItemData(ItemData, EffectTags);
			
			if (!bPlayedDropSound){
				const UCPInventoryComponent* Inventory = NearActor->FindComponentByClass<UCPInventoryComponent>();
				if (Inventory && Inventory->ItemDropSound){
					UGameplayStatics::PlaySoundAtLocation(NearActor, Inventory->ItemDropSound, SpawnLocation);
				}
				bPlayedDropSound = true;
			}
		}
	}
}
