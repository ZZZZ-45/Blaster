// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BuffComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BLASTER_API UBuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UBuffComponent();
	friend class ABlasterCharacter;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void Heal(float HealthAmount, float HealingTime);
	void ReplenishShield(float ShieldReplenishAmount, float ShieldReplenishTime);
	void BuffSpeed(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffSpeedTime);
	void BuffJump(float BuffJumpZVelocity, float BuffTime);
	void SetInitialSpeed(float Base, float Crouch);
	void SetInitialJumpZVelocity(float Velocity);
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	void HealRampUp(float DeltaTime);
	void ShieldlRampUp(float DeltaTime);

private:
	UPROPERTY()
	class ABlasterCharacter* Character;
	//
	//生命Buff
	//
	bool bHealing = false;
	float HealingRate = 0.f;
	float AmountToHeal = 0.f;
	//-------------
	// 
	// 护盾Buff
	// 
	bool bReplenishShield = false;
	float ShieldReplenishRate = 0.f;
	float AmountToShieldReplenish = 0.f;
	//
	//速度Buff
	//
	FTimerHandle SpeedBuffTimer;
	void ResetSpeeds();
	float InitialBaseSpeed;
	float InitialCrouchSpeed;
	UFUNCTION(NetMulticast,Reliable)
	void MulticastSpeedBuff(float BaseSpeed, float CrouchSpeed);
	//-----------------------------------
	//
	//跳跃Buff
	// 
	FTimerHandle JumpBuffTimer;
	float InitialJumpZVelocity;
	void ResetJump();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastJumpBuff(float JumpZVelocity);
public:	
	
		
};
