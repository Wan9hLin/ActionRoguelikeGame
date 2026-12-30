// Fill out your copyright notice in the Description page of Project Settings.


#include "RogueAICharacter.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "SharedGameplayTag.h"
#include "ActionSystem/RogueActionSystemComponent.h"
#include "ActionSystem/RogueAttributeSet.h"
#include "Core/RogueGameInstance.h"
#include "GameFramework/CharacterMovementComponent.h"


ARogueAICharacter::ARogueAICharacter()
{
	ActionSystemComponent = CreateDefaultSubobject<URogueActionSystemComponent>(TEXT("ActionSystemComp"));
	ActionSystemComponent->SetDefaultAttributeSet(URogueMonsterAttributeSet::StaticClass());
	
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void ARogueAICharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	
	GetMesh()->SetOverlayMaterialMaxDrawDistance(1);
	
	ActionSystemComponent->GameplayTagUpdated.AddDynamic(this, &ThisClass::OnGameplayTagUpdated);
}

void ARogueAICharacter::BeginPlay()
{
	Super::BeginPlay();
	
	URogueGameInstance* GI = GetGameInstance<URogueGameInstance>();
	check(GI);
	GI->AliveMonsters.Add(this);
}

void ARogueAICharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	URogueGameInstance* GI = GetGameInstance<URogueGameInstance>();
	GI->AliveMonsters.RemoveSingleSwap(this, EAllowShrinking::No);
}

float ARogueAICharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
                                    class AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	
	ActionSystemComponent->ApplyAttributeChange(SharedGameplayTag::Attribute_Health, -ActualDamage, Base);
	
	GetMesh()->SetOverlayMaterialMaxDrawDistance(0);
	
	//GetMesh()->SetScalarParameterValueOnMaterials("TimeToHit", GetWorld()->TimeSeconds);
	GetMesh()->SetCustomPrimitiveDataFloat(0, GetWorld()->TimeSeconds);
	
	GetWorldTimerManager().SetTimer(OverlayTimerHandle, [this]()
	{
		GetMesh()->SetOverlayMaterialMaxDrawDistance(1);
	}, 1.0f, false);
	
	// @todo: handle death, remove from AliveMonsters array
	
	return ActualDamage;
}

void ARogueAICharacter::OnGameplayTagUpdated(FGameplayTag UpdateTag, int32 NewCount)
{
	if (!UpdateTag.MatchesTag(SharedGameplayTag::StatusEffect_Stunned))
	{
		return;
	}
	
	const bool bWasAdded = NewCount > 0;
	
	GetCharacterMovement()->SetMovementMode(bWasAdded ? MOVE_None : MOVE_Walking);
	
	if (AAIController* AIC = Cast<AAIController>(GetController()))
	{
		if (UBrainComponent* Brain = AIC->GetBrainComponent())
		{
			if (bWasAdded)
			{
				Brain->PauseLogic(TEXT("StunApplied"));
			}
			else
			{
				Brain->ResumeLogic(TEXT("StunRemoved"));
			}
		}
	}
	
	// Animation
	if (bWasAdded)
	{
		PlayAnimMontage(StunnedAnimation);
	}
}
