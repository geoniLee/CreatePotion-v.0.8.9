#pragma once

#include "CoreMinimal.h"
#include "Components/CPInteractableComponent.h"
#include "Resource/CPResourceType.h"
#include "CPHarvestComponent.generated.h"

class UCPResourceDefinition;
class UCPHarvestProfile;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CREATEPOTION_API UCPHarvestComponent : public UCPInteractableComponent
{
	GENERATED_BODY()
	
public:
	UCPHarvestComponent();
	
	void Initialize(const FCPResourceNodeKey& InNodeKey, UCPResourceDefinition* InDefinition,
		int32 InHarvestMultiplier, UCPHarvestProfile* InRuntimeProfile = nullptr,
		bool bInVineProtected = false);
	
	virtual void BeginFocus(AActor* Interactor) override;
	virtual bool CanInteract() const override;
	virtual void BeginTimeInteraction(AActor* Interactor) override;
	virtual bool TryInteract(AActor* Interactor) override;
	virtual UCPInteractionSession* CreateInteractionSession(UObject* SessionOwner, AActor* Interactor) override;
	virtual bool UseInteractionSession() const override;
	
	const UCPHarvestProfile* GetHarvestProfile() const;
	uint32 GetResourceRevision() const { return ResourceRevision; }
	void StopHarvestPresentation(AActor* Interactor);
	UAnimMontage* GetHarvestMontage() const { return HarvestMontage.Get(); }
	
private:
	void PlayHarvestPresentation(AActor* Interactor);
	
	UPROPERTY(Transient) TObjectPtr<UCPResourceDefinition> ResourceDefinition;
	FCPResourceNodeKey NodeKey;
	
	UPROPERTY(Transient)
	TObjectPtr<UCPHarvestProfile> RuntimeHarvestProfile;
	
	int32 HarvestMultiplier = 1;
	uint32 ResourceRevision = 0;
	bool bHarvestCommitted = false;
	bool bCommitInProgress = false;
	bool bVineProtected = false;
	
	UPROPERTY(EditDefaultsOnly, Category="Resource|Animation")
	TObjectPtr<UAnimMontage> HarvestMontage;
	
	UPROPERTY(EditDefaultsOnly, Category="Resource|Sound")
	TObjectPtr<USoundBase> HarvestSound;
};