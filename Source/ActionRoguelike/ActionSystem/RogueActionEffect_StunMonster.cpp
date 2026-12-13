// Fill out your copyright notice in the Description page of Project Settings.


#include "RogueActionEffect_StunMonster.h"

#include "SharedGameplayTag.h"

URogueActionEffect_StunMonster::URogueActionEffect_StunMonster()
{
	Duration = 2.5f;
	bResetDurationOnStackIncrease = false;
	GrantTags.AddTag(SharedGameplayTag::StatusEffect_Stunned);
}
