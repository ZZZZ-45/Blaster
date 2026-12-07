// Fill out your copyright notice in the Description page of Project Settings.


#include "PickupSpawnPoint.h"

// Sets default values
APickupSpawnPoint::APickupSpawnPoint()
{
 
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
}

// Called when the game starts or when spawned
void APickupSpawnPoint::BeginPlay()
{
	Super::BeginPlay();
	StartSpawnPickupTimer((AActor*)nullptr);
}



void APickupSpawnPoint::SpawnPickup()
{
	int32 NumPickupClasses = PickupClasses.Num();
	if (NumPickupClasses == 0)return;
	int32 Selection = FMath::RandRange(0, NumPickupClasses - 1);
	PickupItem =GetWorld()->SpawnActor<APickup>(
		PickupClasses[Selection],
		GetActorTransform()
	);
	if (HasAuthority() && PickupItem)
	{
		PickupItem->OnDestroyed.AddDynamic(this, &APickupSpawnPoint::StartSpawnPickupTimer);
	}
}

void APickupSpawnPoint::StartSpawnPickupTimer(AActor* DestroyedActor)
{
	float SpawnTime = FMath::RandRange(SpawnPickupTimeMin, SpawnPickupTimeMax);
	GetWorld()->GetTimerManager().SetTimer(
		SpawnPickupTimer,
		this,
		&APickupSpawnPoint::SpawnPickupTimerFinished,
		SpawnTime
	);
}

void APickupSpawnPoint::SpawnPickupTimerFinished()
{
	if (HasAuthority())
	{
		SpawnPickup();
	}

}
