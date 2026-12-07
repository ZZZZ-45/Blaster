// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "Blaster/PlayerController/BlasterPlayerController.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "BlasterGameMode.generated.h"

//定义比赛状态
namespace MatchState
{
	extern BLASTER_API const FName Cooldown;//冷却状态，比赛时长以达到，显示获胜者并开启/冷却计时器
}
/**
 * 
 */
UCLASS()
class BLASTER_API ABlasterGameMode : public AGameMode
{
	GENERATED_BODY()
public:
	ABlasterGameMode();
	UPROPERTY(EditDefaultsOnly)
	float WarmupTime = 10.0f;
	UPROPERTY(EditDefaultsOnly)
	float MatchTime = 120.0f;
	float LevelStartingTime = 1.0f;
	UPROPERTY(EditDefaultsOnly)
	float CooldownTime = 10.0f;

	bool bTeamsMatch = false;
	//
	bool bRestartRequested = false;

	virtual void Tick(float DeltaTime) override;
	virtual void PlayerEliminated(ABlasterCharacter* EliminatedCharacter, ABlasterPlayerController* VictimController,
		ABlasterPlayerController* AttackerController);
	virtual void RequestRespawn(ACharacter* EliminatedCharacter, AController* EliminatedController);

	void PlayerLeftGame(ABlasterPlayerState* BlasterPlayerState);
	FORCEINLINE float GetCountdownTime()const { return CountdownTime; }

	virtual float CalculateDamage(AController* Attacker,AController* Victim,float BaseDamage);
protected:
	virtual void BeginPlay() override;
	virtual void OnMatchStateSet() override;
	
private:
	float CountdownTime = 0.0f;
	
};
