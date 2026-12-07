// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pickup.generated.h"

UCLASS()
class BLASTER_API APickup : public AActor
{
	GENERATED_BODY()
	
public:	
	
	APickup();
	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed()override;

protected:
	
	virtual void BeginPlay() override;
	UFUNCTION()
	virtual void OnSphereOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
	UPROPERTY(EditAnywhere)
	float BaseTurnRate = 45.f;

private:
	UPROPERTY(EditAnywhere)
	class USphereComponent* OverlapSphere;
	//拾取音效
	UPROPERTY(EditAnywhere,Category="Sound")
	class USoundCue* PickupSound;
	UPROPERTY(EditAnywhere)
	UStaticMeshComponent* PickupMesh;
	//Buff的Niagara特效用于Buff
	UPROPERTY(VisibleAnywhere)
	class UNiagaraComponent* PickupEffectComponent;
	//Buff被拾取时的Niagara特效用于Buff
	UPROPERTY(EditAnywhere)
	class UNiagaraSystem* PickupEffect;

	FTimerHandle BindOverlapTimer;
	float BindOverlapTime = 0.5f;
	void BindBindOverlapTimeFinished();
public:	
	
	
};
