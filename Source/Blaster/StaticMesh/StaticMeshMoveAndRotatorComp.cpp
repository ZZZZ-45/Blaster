// Fill out your copyright notice in the Description page of Project Settings.


#include "StaticMeshMoveAndRotatorComp.h"
#include "Kismet/GameplayStatics.h"

// Sets default values for this component's properties
UStaticMeshMoveAndRotatorComp::UStaticMeshMoveAndRotatorComp()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UStaticMeshMoveAndRotatorComp::BeginPlay()
{
	Super::BeginPlay();

	//设置初始当前位置
	Owner = GetOwner();
	if (bIsLoopMove && Owner)
	{
		StartLocation = Owner->GetActorLocation();
		CurrentLocation = StartLocation;
	}
}


// Called every frame
void UStaticMeshMoveAndRotatorComp::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bIsLoopMove && Owner)
	{
		float DistanceToTarget = FVector::Dist(CurrentLocation, TargetLocation);
		if (DistanceToTarget <= 1.f)
		{
			FVector Init = StartLocation;
			StartLocation = TargetLocation;
			TargetLocation = Init;
		}
		CurrentLocation = FMath::VInterpConstantTo(CurrentLocation, TargetLocation, DeltaTime, LoopMoveSpeed);
		Owner->SetActorLocation(CurrentLocation);
	}
	


}

