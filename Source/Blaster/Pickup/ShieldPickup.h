// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Pickup.h"
#include "ShieldPickup.generated.h"

/**
 * 
 */
UCLASS()
class BLASTER_API AShieldPickup : public APickup
{
	GENERATED_BODY()

public:
	AShieldPickup();
	virtual void OnSphereOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	)override;
protected:

private:
	//回复的总生命值
	UPROPERTY(EditAnywhere)
	float ShieldReplenishAmount = 100.f;
	//缓慢回复生命值的时间
	UPROPERTY(EditAnywhere)
	float ShieldReplenishTime = 5.0f;
};
