// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RogueAICharacter.generated.h"

struct FGameplayTag;
class URogueMonsterData;
class URogueActionSystemComponent;

UCLASS(Abstract)
class ACTIONROGUELIKE_API ARogueAICharacter : public ACharacter
{
	GENERATED_BODY()

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<URogueActionSystemComponent> ActionSystemComponent;
	
	UPROPERTY(EditDefaultsOnly, Category="Animation")
	TObjectPtr<UAnimMontage> StunnedAnimation;
	
	UFUNCTION()
	void OnGameplayTagUpdated(FGameplayTag UpdateTag, int32 NewCount);
	
	UPROPERTY(Transient)
	TObjectPtr<URogueMonsterData> MonsterData;
	
public:
	
	URogueActionSystemComponent* GetActionSystemComponent() const
	{
		return ActionSystemComponent;
	}
	
	URogueMonsterData* GetMonsterData() const
	{
		return MonsterData;
	}
	
	void SetMonsterData(URogueMonsterData* NewMonsterData)
	{
		check(MonsterData == nullptr);
		MonsterData = NewMonsterData;
	}

	ARogueAICharacter();
	
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	virtual void PostInitializeComponents() override;
	
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
protected:
	FTimerHandle OverlayTimerHandle;
};
