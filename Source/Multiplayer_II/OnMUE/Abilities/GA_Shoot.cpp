// Fill out your copyright notice in the Description page of Project Settings.


#include "OnMUE/Abilities/GA_Shoot.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "OnMUE/Actors/OnMUEWC.h"
#include "OnMUE/Data/IAimSource.h"
#include "OnMUE/Data/WeaponData.h"

UGA_Shoot::UGA_Shoot()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}

void UGA_Shoot::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	AActor* AvatarActor = GetAvatarActorFromActorInfo();
	if (!AvatarActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	//1. Obtener el WeaponComponent y validar que tenga WeaponData equipado
	UOnMUEWC* WeaponComp = AvatarActor->FindComponentByClass<UOnMUEWC>();
	if (!WeaponComp || !WeaponComp->GetWeaponData())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	//2. Ejecutar el LineTrace y el daño unicamente en el servidor (Autoritativo)
	if (HasAuthority(&ActivationInfo))
	{
		FVector Origin;
		FVector Direction;
		if (IAimSource* AimInterface = Cast<IAimSource>(AvatarActor))
		{
			Origin = AimInterface->GetAimOrigin();
			Direction = AimInterface->GetAimDirection();
		}
		else
		{
			//Security fallback if the owner has no Interface
			FRotator ViewRotation;
			AvatarActor->GetActorEyesViewPoint(Origin, ViewRotation);
			Direction = ViewRotation.Vector();
		}
		
		//Calculate the end of the trace
		FVector EndLocation = Origin + (Direction * 1000);
		
		//3. Line trace execution
		FHitResult HitResult;
		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(AvatarActor); //Ignore yourself
		
		bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Origin, EndLocation, ::ECC_Visibility, QueryParams);
		
		//----- Draw Hit debug line
		DrawDebugLine(
			GetWorld(), 
			Origin, 
			EndLocation, 
			bHit ? FColor::Green : FColor::Red, 
			false, 
			2.0f, 
			0, 
			1.5f);

		if (bHit)
		{
			DrawDebugBox(
				GetWorld(), 
				HitResult.ImpactPoint, 
				FVector(4.0f, 4.0f, 4.0f), 
				FColor::Yellow, 
				false, 
				2.0f, 
				0, 
				1.5f);
		}
		//-----
		
		if (bHit && HitResult.GetActor())
		{
			UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
			UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitResult.GetActor());
			
			if (SourceASC && TargetASC && WeaponComp->GetDamageEffectClass())
			{
				FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
				EffectContext.AddSourceObject(WeaponComp);
				EffectContext.AddHitResult(HitResult);
				
				FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(WeaponComp->GetDamageEffectClass(), GetAbilityLevel(), EffectContext);
				if (SpecHandle.IsValid())
				{
					SpecHandle.Data->SetSetByCallerMagnitude(
						FGameplayTag::RequestGameplayTag(FName("Data.Damage")), 
						WeaponComp->GetWeaponData()->BaseDamage);
					
					SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
				}
			}
		}
	}
	
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
