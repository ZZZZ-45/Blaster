// Fill out your copyright notice in the Description page of Project Settings.


#include "LobbyGameMode.h"
#include "GameFramework/GameStateBase.h"
#include "MultiplayerSessionsSubsystem.h"
#include "Blaster/PlayerState/BlasterPlayerState.h"
#include "Blaster/GameState/BlasterGameState.h"

void ALobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	int32 NumberOfPlayers=GameState.Get()->PlayerArray.Num();
	UGameInstance* GameInstanse = GetGameInstance();
	if (GameInstanse)
	{
		UMultiplayerSessionsSubsystem* Subsystem = GameInstanse->GetSubsystem<UMultiplayerSessionsSubsystem>();
		check(Subsystem);

		if (NumberOfPlayers >= Subsystem->DesiredNumPublicConnections)
		{
			UWorld* World = GetWorld();
			if (World)
			{
				bUseSeamlessTravel = true;
				FString MatchType = Subsystem->DesiredMatchType;
				World->ServerTravel(MatchType + "Map?listen");
			}

		}
	}
}

//移除游戏状态中的玩家状态，并触发广播事件
void ALobbyGameMode::PlayerLeftGame(ABlasterPlayerState* BlasterPlayerState)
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
		//间接触发OnLeftGame广播事件
		BlasterCharacter->Elim(true);
	}

}
