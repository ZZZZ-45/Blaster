// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Blaster/PlayerState/BlasterPlayerState.h"
#include "BlasterGameState.generated.h"

/**
 * 
 */
UCLASS()
class BLASTER_API ABlasterGameState : public AGameState
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(Replicated)
	TArray<ABlasterPlayerState*> TopScoringPlayer;
	void UpdateToScore(ABlasterPlayerState* ScoringPlayer);

	/*
	Team
	*/
	void RedTeamScores();
	void BlueTeamScores();
	UPROPERTY()
	TArray<ABlasterPlayerState*> RedTeam;
	UPROPERTY()
	TArray<ABlasterPlayerState*> BlueTeam;
	UPROPERTY(ReplicatedUsing= OnRep_RedTeamScore)
	float RedTeamScore = 0.f;
	UFUNCTION()
	void OnRep_RedTeamScore();
	UPROPERTY(ReplicatedUsing = OnRep_BlueTeamScore)
	float BlueTeamScore = 0.f;
	UFUNCTION()
	void OnRep_BlueTeamScore();

protected:

private:
	float TopScore = 0.f;
	
};
