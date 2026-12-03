// Fill out your copyright notice in the Description page of Project Settings.


#include "OnMUE/Data/UOnlineAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "Multiplayer_IICharacter.h"
#include "Net/UnrealNetwork.h"


UUOnlineAttributeSet::UUOnlineAttributeSet()
{
	InitHealth(100.0f);
	InitMaxHealth(100.0f);
	InitStamina(100.0f);
	InitArmor(50.0f);
}

void UUOnlineAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UUOnlineAttributeSet, Armor, COND_None, REPNOTIFY_Always);
}

void UUOnlineAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, Health, OldHealth);
}

void UUOnlineAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, MaxHealth, OldMaxHealth);
}

void UUOnlineAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldStamina)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, Stamina, OldStamina);
}

void UUOnlineAttributeSet::OnRep_Armor(const FGameplayAttributeData& OldArmor)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UUOnlineAttributeSet, Armor, OldArmor);
}

void UUOnlineAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp<float>(NewValue, 0.0f, GetMaxHealth());
	}
}

void UUOnlineAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	
	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
		
		if (GetHealth() <= 0.0f)
		{
			AActor* TargetActor = Data.Target.AbilityActorInfo.IsValid() ? Data.Target.AbilityActorInfo->AvatarActor.Get() : nullptr;
			
			if (AMultiplayer_IICharacter* TargetCharacter = Cast<AMultiplayer_IICharacter>(TargetActor))
			{
				TargetCharacter->HandleDeath();
			}
		}
	}
}
