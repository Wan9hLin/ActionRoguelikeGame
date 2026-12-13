// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RogueActionEffect.h"
#include "RogueActionEffect_Overwhelm.generated.h"

/**
 * 
 */
UCLASS()
class ACTIONROGUELIKE_API URogueActionEffect_Overwhelm : public URogueActionEffect
{
	GENERATED_BODY()
	
protected:
	
	UPROPERTY(EditDefaultsOnly, Category="Effect")
	float DamageThreshold = 20.0f;
	
	UPROPERTY(EditDefaultsOnly, Category="Effect")
	float TimeDeltaThreshold = 1.0f;
	
	UPROPERTY(EditDefaultsOnly, Category="Effect")
	TSubclassOf<URogueActionEffect> EffectOnThreshold;
	
	float LastDamageTime = 0.0f;
	float SummedRecentDamage = 0.0f;
	
	FDelegateHandle HealthDelegateHandle;
	
	void OnHealthChanged(FGameplayTag AttributeTag, float NewValue, float OldValue);
	
public:
	URogueActionEffect_Overwhelm();
	
	virtual void StrartAction_Implementation() override;
	virtual void StopAction_Implementation() override;
};
