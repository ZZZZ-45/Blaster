// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StaticMeshMoveAndRotatorComp.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BLASTER_API UStaticMeshMoveAndRotatorComp : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UStaticMeshMoveAndRotatorComp();
	AActor* Owner;
	//是否开启循环移动
	UPROPERTY(EditAnywhere,Category="LoopMove")
	bool bIsLoopMove = false;
	//循环移动的距离
	UPROPERTY(EditAnywhere, Category = "LoopMove")
	FVector TargetLocation = FVector(0.f, 0.f, 0.f);
	//循环移动的速度
	UPROPERTY(EditAnywhere, Category = "LoopMove")
	float LoopMoveSpeed = 100.f;
	FVector StartLocation;
	FVector CurrentLocation;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
