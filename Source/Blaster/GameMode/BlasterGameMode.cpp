// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "Blaster/PlayerState/BlasterPlayerState.h"
#include "Blaster/GameState/BlasterGameState.h"

namespace MatchState
{
	const FName Cooldown = FName("Cooldown");
}

ABlasterGameMode::ABlasterGameMode()
{
	bDelayedStart = true;
	bUseSeamlessTravel = true;   // 新增

}

void ABlasterGameMode::BeginPlay()
{
	Super::BeginPlay();
	LevelStartingTime= GetWorld()->GetTimeSeconds();
}

void ABlasterGameMode::OnMatchStateSet()
{
	Super::OnMatchStateSet();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator();It;++It)
	{
		ABlasterPlayerController* BlasterPlayer = Cast<ABlasterPlayerController>(*It);
		if (BlasterPlayer)
		{
			BlasterPlayer->OnMatchStateSet(MatchState,bTeamsMatch);
		}
	}


}

void ABlasterGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (MatchState == MatchState::WaitingToStart)
	{
		CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds()+ LevelStartingTime;
		if (CountdownTime <= 0.f)
		{
			StartMatch();
		}
	}
	else if (MatchState == MatchState::InProgress)
	{
		CountdownTime= WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountdownTime <= 0.f)
		{
			SetMatchState(MatchState::Cooldown);
		}
	}
	else if (MatchState == MatchState::Cooldown)
	{
		CountdownTime = CooldownTime + WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountdownTime <= 0.f&&!bRestartRequested)
		{
			UWorld* World = GetWorld();
			if (!World) return;

			// 例如 "/Game/Maps/BlasterMap"（去掉 PIE 前缀，PIE 和打包后都能用）
			const FString MapPath = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
			bRestartRequested = true;
			RestartGame();
		}
	}
}
float ABlasterGameMode::CalculateDamage(AController* Attacker, AController* Victim, float BaseDamage)
{
	return BaseDamage;
}
void ABlasterGameMode::PlayerEliminated(ABlasterCharacter* EliminatedCharacter, ABlasterPlayerController* VictimController, ABlasterPlayerController* AttackerController)
{
	if (!AttackerController || !AttackerController->PlayerState)return;
	if(!VictimController || !VictimController->PlayerState)return;
	ABlasterPlayerState* AttackerBlasterPlayerState = Cast<ABlasterPlayerState>(AttackerController->PlayerState);
	ABlasterPlayerState* VictimBlasterPlayerState = Cast<ABlasterPlayerState>(VictimController->PlayerState);
	ABlasterGameState* BlasterGameState = GetGameState<ABlasterGameState>();
	if (AttackerBlasterPlayerState && VictimBlasterPlayerState && AttackerBlasterPlayerState != VictimBlasterPlayerState && BlasterGameState )
	{
		TArray<ABlasterPlayerState*> PlayerCurrentlyInTheLead;
		for (auto& LeadPlayer : BlasterGameState->TopScoringPlayer)
		{
			PlayerCurrentlyInTheLead.Add(LeadPlayer);
		}
		AttackerBlasterPlayerState->AddToScore(1.0f);
		BlasterGameState->UpdateToScore(AttackerBlasterPlayerState);
		VictimBlasterPlayerState->AddToScore(-1.0f);
		BlasterGameState->UpdateToScore(VictimBlasterPlayerState);
		VictimBlasterPlayerState->AddToDefeats(1);
		if (BlasterGameState->TopScoringPlayer.Contains(AttackerBlasterPlayerState))
		{
			ABlasterCharacter* Leader = Cast<ABlasterCharacter>(AttackerBlasterPlayerState->GetPawn());
			if (Leader)
			{
				Leader->MulticastGainedTheLead();
			}
		}

		for (int32 i = 0;i < PlayerCurrentlyInTheLead.Num();i++)
		{
			if (!BlasterGameState->TopScoringPlayer.Contains(PlayerCurrentlyInTheLead[i]))
			{
				ABlasterCharacter* Loser = Cast<ABlasterCharacter>(PlayerCurrentlyInTheLead[i]->GetPawn());
				if (Loser)
				{
					Loser->MulticastLostTheLead();
				}
			}
		}

	}

	if (EliminatedCharacter)
	{
		EliminatedCharacter->Elim(false);
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator();It;++It)
	{
		ABlasterPlayerController* BlasterPlayer = Cast<ABlasterPlayerController>(*It);
		if (BlasterPlayer && AttackerBlasterPlayerState && VictimBlasterPlayerState)
		{
			BlasterPlayer->BroadcastElim(AttackerBlasterPlayerState, VictimBlasterPlayerState);
		}
	}


}

void ABlasterGameMode::RequestRespawn(ACharacter* EliminatedCharacter, AController* EliminatedController)
{
	if (EliminatedCharacter)
	{
		EliminatedCharacter->Reset();
		EliminatedCharacter->Destroy();
	}
	if (EliminatedController)
	{
		TArray<AActor*> PlayerStartActors;
		UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayerStartActors);
		int8 Selection = FMath::RandRange(0, PlayerStartActors.Num() - 1);
		RestartPlayerAtPlayerStart(EliminatedController,PlayerStartActors[Selection]);
	}

}

void ABlasterGameMode::PlayerLeftGame(ABlasterPlayerState* BlasterPlayerState)
{
	if (!BlasterPlayerState)return;
	ABlasterGameState* BlasterGameState = GetGameState<ABlasterGameState>();
	if (BlasterGameState && BlasterGameState->TopScoringPlayer.Contains(BlasterPlayerState))
	{
		BlasterGameState->TopScoringPlayer.Remove(BlasterPlayerState);
	}
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(BlasterPlayerState->GetPawn());
	if (BlasterCharacter)
	{
		BlasterCharacter->Elim(true);
	}

}

