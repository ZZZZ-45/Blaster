// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Weapon.h"
#include "WeaponSpawnPoint.generated.h"

UCLASS()
class BLASTER_API AWeaponSpawnPoint : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponSpawnPoint();
	
	
protected:
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<AWeapon>> WeaponClasses;
	UPROPERTY()
	AWeapon* WeaponItem;
	void SpawnWeapon();
	void SpawnWeaponTimerFinished();
	UFUNCTION()
	void StartSpawnWeaponTimer(AActor* DestroyedActor);
private:
	FTimerHandle SpawnWeaponTimer;
	UPROPERTY(EditAnywhere)
	float SpawnWeaponTimeMin = 60;
	UPROPERTY(EditAnywhere)
	float SpawnWeaponTimeMax = 120;

	

};
