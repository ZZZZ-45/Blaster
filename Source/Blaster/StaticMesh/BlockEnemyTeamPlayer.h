// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "Blaster/BlasterTypes/Team.h"
#include "BlockEnemyTeamPlayer.generated.h"

UCLASS()
class BLASTER_API ABlockEnemyTeamPlayer : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABlockEnemyTeamPlayer();
	// Called every frame
	

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;


private:
	UPROPERTY(VisibleAnywhere)
	UBoxComponent* BoxComp;
	
public:	
	UPROPERTY(EditAnywhere)
	ETeam Team;
	UBoxComponent* GetBox() const { return BoxComp; }

};
