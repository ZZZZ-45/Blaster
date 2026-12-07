// Fill out your copyright notice in the Description page of Project Settings.


#include "BuffComponent.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

// Sets default values for this component's properties
UBuffComponent::UBuffComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UBuffComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}
void UBuffComponent::SetInitialSpeed(float Base, float Crouch)
{
	InitialBaseSpeed = Base;
	InitialCrouchSpeed = Crouch;
}

void UBuffComponent::SetInitialJumpZVelocity(float Velocity)
{
	InitialJumpZVelocity = Velocity;
}

// Called every frame
void UBuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
	HealRampUp(DeltaTime);
	ShieldlRampUp(DeltaTime);
}
//--------------------------------------------------------------
void UBuffComponent::Heal(float HealthAmount, float HealingTime)
{
	bHealing = true;
	HealingRate = HealthAmount / HealingTime;
	AmountToHeal += HealthAmount;
}

void UBuffComponent::HealRampUp(float DeltaTime)
{
	if (!bHealing || !Character || Character->IsElimmed())return;
	const float HealThisFrame = HealingRate * DeltaTime;
	if (Character)
	{
		if (AmountToHeal <= 0 || Character->GetHealth() >= Character->GetMaxHealth())
		{
			bHealing = false;
			AmountToHeal = 0.f;
		}
		Character->SetHealth(FMath::Clamp(Character->GetHealth() + HealThisFrame,0, Character->GetMaxHealth()));
		Character->UpdateHUDHealth();
		AmountToHeal -= HealThisFrame;
		
	}
}

//------------------------------------------------------------------------
void UBuffComponent::ReplenishShield(float ShieldReplenishAmount, float ShieldReplenishTime)
{
	bReplenishShield = true;
	ShieldReplenishRate = ShieldReplenishAmount / ShieldReplenishTime;
	AmountToShieldReplenish = ShieldReplenishAmount;
}
void UBuffComponent::ShieldlRampUp(float DeltaTime)
{
	if (!bReplenishShield || !Character || Character->IsElimmed())return;
	const float ReplenishShieldThisFrame = ShieldReplenishRate * DeltaTime;
	if (Character)
	{
		if (AmountToShieldReplenish <= 0 || Character->GetShield() >= Character->GetMaxShield())
		{
			bReplenishShield = false;
			AmountToShieldReplenish = 0.f;
		}
		Character->SetShield(FMath::Clamp(Character->GetShield() + ReplenishShieldThisFrame, 0, Character->GetMaxShield()));
		Character->UpdateHUDShield();
		AmountToShieldReplenish -= ReplenishShieldThisFrame;

	}
}


//------------------------------------------------
void UBuffComponent::BuffSpeed(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffSpeedTime)
{
	if (!Character)return;
	Character->GetWorldTimerManager().SetTimer(
		SpeedBuffTimer,
		this,
		&UBuffComponent::ResetSpeeds,
		BuffSpeedTime
	);
	if (Character && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = BuffBaseSpeed;
		Character->GetCharacterMovement()->MaxWalkSpeedCrouched = BuffCrouchSpeed;
	}
	MulticastSpeedBuff(BuffBaseSpeed, BuffCrouchSpeed);
}

void UBuffComponent::ResetSpeeds()
{
	if (Character&&Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = InitialBaseSpeed;
		Character->GetCharacterMovement()->MaxWalkSpeedCrouched = InitialCrouchSpeed;
	}
	MulticastSpeedBuff(InitialBaseSpeed, InitialCrouchSpeed);
}


void UBuffComponent::MulticastSpeedBuff_Implementation(float BaseSpeed, float CrouchSpeed)
{
	if (Character && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = BaseSpeed;
		Character->GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	}
}
//-----------------------------------------

void UBuffComponent::BuffJump(float BuffJumpZVelocity, float BuffTime)
{
	if (!Character)return;
	Character->GetWorldTimerManager().SetTimer(
		JumpBuffTimer,
		this,
		&UBuffComponent::ResetJump,
		BuffTime
	);
	if (Character && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->JumpZVelocity = BuffJumpZVelocity;
		
	}
	MulticastJumpBuff(BuffJumpZVelocity);
}

void UBuffComponent::ResetJump()
{
	if (Character && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->JumpZVelocity = InitialJumpZVelocity;
	}
	MulticastJumpBuff(InitialJumpZVelocity);
}

void UBuffComponent::MulticastJumpBuff_Implementation(float JumpZVelocity)
{
	if (Character && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->JumpZVelocity = JumpZVelocity;
	}

}



//-----------------------------------------