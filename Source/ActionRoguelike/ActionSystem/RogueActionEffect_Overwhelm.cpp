// Fill out your copyright notice in the Description page of Project Settings.


#include "RogueActionEffect_Overwhelm.h"

#include "ActionRoguelike.h"
#include "RogueActionEffect_StunMonster.h"
#include "RogueActionSystemComponent.h"
#include "SharedGameplayTag.h"


URogueActionEffect_Overwhelm::URogueActionEffect_Overwhelm()
{
	// Since the stun for monsters is entirely in C++, we can assign it directly here instead of a Blueprint Class
	EffectOnThreshold = URogueActionEffect_StunMonster::StaticClass();
}

void URogueActionEffect_Overwhelm::StrartAction_Implementation()
{
	Super::StrartAction_Implementation();
	
	HealthDelegateHandle = GetOwningComponent()->GetAttributeListener(SharedGameplayTag::Attribute_Health)
		.AddUObject(this, &ThisClass::OnHealthChanged);
}

void URogueActionEffect_Overwhelm::StopAction_Implementation()
{
	Super::StopAction_Implementation();	
	
	GetOwningComponent()->GetAttributeListener(SharedGameplayTag::Attribute_Health).Remove(HealthDelegateHandle);
}

void URogueActionEffect_Overwhelm::OnHealthChanged(FGameplayTag AttributeTag, float NewValue, float OldValue)
{
	const float Delta = NewValue - OldValue;
	if (Delta >= 0.0f)
	{
		// ignore healing
		return;
	}
	
	if (GetOwningComponent()->GetActiveTags().HasTag(SharedGameplayTag::StatusEffect_Stunned))
	{
		return;
	}
	
	const float TimeNow = GetWorld()->TimeSeconds;
	
	if (TimeNow - LastDamageTime < TimeDeltaThreshold)
	{
		SummedRecentDamage += -Delta;
	}
	else
	{
		SummedRecentDamage = -Delta;
	}
	
	LastDamageTime = TimeNow;
	
	UE_LOG(LogGame, Log, TEXT("Overwhelm %s: recent damage %.1f / %.1f"),
		*GetNameSafe(GetOwningComponent()->GetOwner()), SummedRecentDamage, DamageThreshold);
	
	if (SummedRecentDamage >= DamageThreshold)
	{
		GetOwningComponent()->GrantAction(EffectOnThreshold);
		
		SummedRecentDamage = 0.0f;
		LastDamageTime = 0.0f;
	}
}