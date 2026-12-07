// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterPlayerController.h"
#include "Blaster/HUD/BlasterHUD.h"
#include "Blaster/HUD/CharacterOverlap.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Blaster/GameMode/BlasterGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Blaster/BlasterComponent/CombatComponent.h"
#include "Blaster/GameState/BlasterGameState.h"
#include "EnhancedInputSubsystems.h"
#include "Blaster/HUD/ReturnToMainMenu.h"
#include "EnhancedInputComponent.h"
#include "Blaster/BlasterTypes/Announcement.h"

//添加输入映射
void ABlasterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent(); // 必须先调用父类
	// 3. 将你的 IMC 添加到本地玩家子系统，这样按键才能真正起作用
	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (IMC)
			{
				Subsystem->AddMappingContext(IMC, 0);
			}
		}
	}
	// 将默认的 InputComponent 转换为增强输入组件
	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if(EIC)
	{
		// 2. 绑定动作
		if (OutAction)
		{
			EIC->BindAction(OutAction, ETriggerEvent::Started, this, &ABlasterPlayerController::ShowReturnToMainMenu);
		}
	}
}

//q绑定的动作
void ABlasterPlayerController::ShowReturnToMainMenu()
{
	if (!ReturnToMainMenuWidget)return;
	ReturnToMainMenu = ReturnToMainMenu == nullptr ? CreateWidget<UReturnToMainMenu>(this, ReturnToMainMenuWidget) : ReturnToMainMenu;
	if (ReturnToMainMenu)
	{
		bReturnToMainMenuOpen = !bReturnToMainMenuOpen;
		if (bReturnToMainMenuOpen)
		{
			ReturnToMainMenu->MenuSetup();
		}
		else
		{
			ReturnToMainMenu->MenuTearDown();
		}
	}
	
}

//该复制的变量
void ABlasterPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABlasterPlayerController, MatchState);
	DOREPLIFETIME(ABlasterPlayerController, bShowTeamScores);
}
//------------------------------

//由ABlasterGameMode::PlayerEliminated(ABlasterCharacter* EliminatedCharacter, ABlasterPlayerController* VictimController, ABlasterPlayerController* AttackerController)调用

void ABlasterPlayerController::BroadcastElim(APlayerState* Attacker, APlayerState* Victim)
{
	ClientElimAnnouncement(Attacker,Victim);
}

void ABlasterPlayerController::ClientElimAnnouncement_Implementation(APlayerState* Attacker, APlayerState* Victim)
{
	APlayerState* Self = GetPlayerState<APlayerState>();
	if (Attacker && Victim && Self)
	{
		if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
		if (BlasterHUD)
		{
			if (Attacker == Self && Victim!=Self)
			{
				BlasterHUD->AddElimAnnouncement("You", Victim->GetPlayerName());
				return;
			}
			else if (Victim == Self && Attacker != Self)
			{
				BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "You!");
				return;
			}
			else if (Attacker == Self && Victim == Self)
			{
				BlasterHUD->AddElimAnnouncement("You", "Yourself!");
				return;
			}
			else if (Attacker == Victim && Attacker != Self)
			{
				BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "Themselves!");
			}
			BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), Victim->GetPlayerName());
		}
	}
}
//-----------------------------
void ABlasterPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	ServerCheckMatchState();
	
}

void ABlasterPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SetHUDTime();
	CheckTimeSync(DeltaTime);
	PollInit();
	CheckPing(DeltaTime);
	
}

void ABlasterPlayerController::CheckPing(float DeltaTime)
{
	HighPingRunningTime += DeltaTime;
	if (HighPingRunningTime > CheckPingFrequency)
	{
		PlayerState = PlayerState == nullptr ? GetPlayerState<ABlasterPlayerState>() : PlayerState;
		if (PlayerState)
		{
			if (PlayerState->GetPingInMilliseconds() > HighPingThreshold)
			{
				HightPingWarning();
				PingAnimationRunningTime = 0;
				ServerReportPingStatus(true);
			}
			else
			{
				ServerReportPingStatus(false);
			}
		}
		HighPingRunningTime = 0;
	}
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->IsAnimationPlaying(BlasterHUD->CharacterOverlap->HightPingAnimation))
	{
		PingAnimationRunningTime += DeltaTime;
		if (PingAnimationRunningTime > HighPingDuration)
		{
			StopHightPingWarning();
			PingAnimationRunningTime = 0;
		}
	}
}
//Ping值的大小
void ABlasterPlayerController::ServerReportPingStatus_Implementation(bool bHitPing)
{
	HighPingDelegate.Broadcast(bHitPing);
}


void ABlasterPlayerController::CheckTimeSync(float DeltaTime)
{
	TimeSyncRunning += DeltaTime;
	if (IsLocalController() && TimeSyncRunning >= TimeSyncFrequency)
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
		TimeSyncRunning = 0.0f;
	}
}

void ABlasterPlayerController::ServerRequestServerTime_Implementation(float TimeOfClientRequest)
{
	float ServerTimeOfReceipt = GetWorld()->GetTimeSeconds();
	ClientReportServerTime(TimeOfClientRequest, ServerTimeOfReceipt);
}
void ABlasterPlayerController::ClientReportServerTime_Implementation(float TimeOfClientRequest, float TimeOfServerReceivedClientRequest)
{
	float RoundTripTime = GetWorld()->GetTimeSeconds() - TimeOfClientRequest;
	SingleTripTime= (0.5f * RoundTripTime);
	float CurrentServerTime = TimeOfServerReceivedClientRequest + SingleTripTime;
	ClientServerDelta = CurrentServerTime - GetWorld()->GetTimeSeconds();

}
float ABlasterPlayerController::GetServerTime()
{
	if (HasAuthority())return GetWorld()->GetTimeSeconds();
	return GetWorld()->GetTimeSeconds() + ClientServerDelta;
}

void ABlasterPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	if (IsLocalController())
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
	}

}

void ABlasterPlayerController::OnMatchStateSet(FName State,bool bTeamMatch)
{
	MatchState = State;
	if (MatchState == MatchState::WaitingToStart)
	{
		HandleWaitingToStart();
	}
	if (MatchState == MatchState::InProgress)
	{
		HandleMatchHasStarted(bTeamMatch);
	}
	else if (MatchState ==MatchState::Cooldown)
	{
		HandleCooldown();
	}
}

void ABlasterPlayerController::HandleMatchHasStarted(bool bTeamMatch)
{
		if(HasAuthority())bShowTeamScores = bTeamMatch;
		if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
		if (BlasterHUD)
		{
			BlasterHUD->AddCharacterOverlay();
			if (BlasterHUD->Announcement)
			{
				BlasterHUD->Announcement->SetVisibility(ESlateVisibility::Hidden);
			}
			if (!HasAuthority())return;
			bShowTeamScores = bTeamMatch;
			OnRep_ShowTeamScores();   // 主机手动调用；远程 Controller 在服务器上没有 HUD，调用不会有任何效果
		}
}

void ABlasterPlayerController::HandleCooldown()
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap)
	{
		BlasterHUD->CharacterOverlap->RemoveFromParent();
		if (BlasterHUD->Announcement && BlasterHUD->Announcement->AnnouncementText && BlasterHUD->Announcement->InfoText)
		{
			BlasterHUD->Announcement->SetVisibility(ESlateVisibility::Visible);
			FString AnnouncementText = Announcement::NewMatchStartsIn;
			BlasterHUD->Announcement->AnnouncementText->SetText(FText::FromString(AnnouncementText));
			ABlasterGameState* BlasterGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
			ABlasterPlayerState* BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();
			if (BlasterGameState)
			{
				TArray<ABlasterPlayerState*>  TopPlayers = BlasterGameState->TopScoringPlayer;
				FString InfoTextString=bShowTeamScores?GetTeamsInfoText(BlasterGameState): GetInfoText(TopPlayers);
				BlasterHUD->Announcement->InfoText->SetText(FText::FromString(InfoTextString));
			}
			
		}
	}
	ABlasterCharacter* Characterer = Cast<ABlasterCharacter>(GetPawn());
	if (Characterer && Characterer->GetCombat())
	{
		Characterer->bDisableGameplay = true;
		Characterer->GetCombat()->Fire(false);
	}
}

FString ABlasterPlayerController::GetInfoText(const TArray<class ABlasterPlayerState*>& Players)
{
	FString InfoTextString;
	ABlasterPlayerState* BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();
	if (!BlasterPlayerState)return FString();
	if (Players.Num() == 0)
	{
		InfoTextString = Announcement::ThereIsNoWinner;
	}
	else if (Players.Num() == 1 && Players[0] == BlasterPlayerState)
	{
		InfoTextString = Announcement::YouAreTheWinner;
	}
	else if (Players.Num() == 1)
	{
		InfoTextString = FString::Printf(TEXT("Winner:\n%s"), *Players[0]->GetPlayerName());
	}
	else if (Players.Num() > 1)
	{
		InfoTextString = Announcement::PlayersTiedForTheWin;
		for (auto TopPlayer : Players)
		{
			InfoTextString.Append(FString::Printf(TEXT("%s\n"), *TopPlayer->GetPlayerName()));
		}
	}
	return InfoTextString;
}

FString ABlasterPlayerController::GetTeamsInfoText(ABlasterGameState* BlasterGameState)
{
	if(!BlasterGameState)return FString();
	FString InfoTextString;

	int32 RedTeamScore = BlasterGameState->RedTeamScore;
	int32 BlueTeamScore = BlasterGameState->BlueTeamScore;

	if (RedTeamScore == 0 && BlueTeamScore == 0)
	{
		InfoTextString = Announcement::ThereIsNoWinner;
	}
	else if (RedTeamScore == BlueTeamScore)
	{
		InfoTextString = Announcement::TeamsTiedForTheWin;
		InfoTextString.Append(Announcement::RedTeam);
		InfoTextString.Append(TEXT("\n"));
		InfoTextString.Append(Announcement::BlueTeam);
		InfoTextString.Append(TEXT("\n"));
	}
	else if (RedTeamScore > BlueTeamScore)
	{
		InfoTextString = Announcement::RedTeamWins;
		InfoTextString.Append(TEXT("\n"));
		InfoTextString.Append(FString::Printf(TEXT("%s:%d\n"), *Announcement::RedTeam, RedTeamScore));
		InfoTextString.Append(FString::Printf(TEXT("%s:%d\n"), *Announcement::BlueTeam, BlueTeamScore));
	}
	else if (RedTeamScore <  BlueTeamScore)
	{
		InfoTextString = Announcement::BlueTeamWins;
		InfoTextString.Append(TEXT("\n"));
		InfoTextString.Append(FString::Printf(TEXT("%s:%d\n"), *Announcement::BlueTeam, BlueTeamScore));
		InfoTextString.Append(FString::Printf(TEXT("%s:%d\n"), *Announcement::RedTeam, RedTeamScore));
		
	}

	return InfoTextString;
}

void ABlasterPlayerController::PollInit()
{
	if (!IsLocalController()) return;
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (!BlasterHUD) return;
	// 1. Announcement：与 CharacterOverlap 无关，单独处理
	//    MatchState 还没同步到客户端时条件不成立，下一帧会继续重试
	if (!bHasAddAnnouncement && MatchState == MatchState::WaitingToStart)
	{
		BlasterHUD->AddAnnouncement();
		bHasAddAnnouncement = (BlasterHUD->Announcement != nullptr);
	}
	if (!CharacterOverlap)
	{
		if (BlasterHUD && BlasterHUD->CharacterOverlap)
		{
			CharacterOverlap = BlasterHUD->CharacterOverlap;
			if (CharacterOverlap)
			{
				if(bInitializeHealth)SetHUDHealth(HUDHealth, HUDMaxHealth);
				if (bInitializeShield)SetHUDShield(HUDShield, HUDMaxShield);
				if (bInitializeScore)SetHUDScore(HUDScore);
				if (bInitializeDefeats)SetHUDDefeats(HUDDefeats);
				if (bInitializeCarriedAmmo)SetHUDCarriedAmmo(HUDCarriedAmmo);
				if (bInitializeWeaponAmmo)SetHUDWeaponAmmo(HUDWeaponAmmo);
				ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(GetPawn());
				if (BlasterCharacter && BlasterCharacter->GetCombat() && bInitializeGrenades)
				{
					SetHUDGrenades(BlasterCharacter->GetCombat()->GetGrenades());
				}
				if (bShowTeamScores)
				{
					InitTeamScores();
				}
				else
				{
					HideTeamScores();
				}
				
			}
		}
	}
}

void ABlasterPlayerController::HightPingWarning()
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->HighPingImage && BlasterHUD->CharacterOverlap->HightPingAnimation)
	{
		BlasterHUD->CharacterOverlap->HighPingImage->SetOpacity(1);
		BlasterHUD->CharacterOverlap->PlayAnimation(
			BlasterHUD->CharacterOverlap->HightPingAnimation,
			0.f,
			5
			);
	}
}

void ABlasterPlayerController::StopHightPingWarning()
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->HighPingImage && BlasterHUD->CharacterOverlap->HightPingAnimation)
	{
		BlasterHUD->CharacterOverlap->HighPingImage->SetOpacity(0);
		if (BlasterHUD->CharacterOverlap->IsAnimationPlaying(BlasterHUD->CharacterOverlap->HightPingAnimation))
		{
			BlasterHUD->CharacterOverlap->StopAnimation(BlasterHUD->CharacterOverlap->HightPingAnimation);
		}
	}
}



void ABlasterPlayerController::ServerCheckMatchState_Implementation()
{
	ABlasterGameMode* GameMode = Cast<ABlasterGameMode>(UGameplayStatics::GetGameMode(this));
	if (GameMode)
	{
		WarmupTime= GameMode->WarmupTime;
		MatchTime = GameMode->MatchTime;
		LevelStartingTime = GameMode->LevelStartingTime;
		MatchState = GameMode->GetMatchState();
		CooldownTime = GameMode->CooldownTime;
		ClientJoinMidgame(MatchState, WarmupTime, MatchTime, LevelStartingTime, CooldownTime);

		if (BlasterHUD && MatchState== MatchState::WaitingToStart)
		{
			BlasterHUD->AddAnnouncement();
		}
	}


}


void ABlasterPlayerController::ClientJoinMidgame_Implementation(FName StateOfMatch,float Warmup,float Match,float LevelStarting,float Cooldown)
{
	WarmupTime = Warmup;
	MatchTime = Match;
	LevelStartingTime = LevelStarting;
	MatchState = StateOfMatch;
	CooldownTime = Cooldown;
	OnMatchStateSet(MatchState);
	if (MatchState == MatchState::WaitingToStart && !HasAuthority())//如果是客户端并且比赛状态是等待开始，那么添加公告
	{
		if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
		if (BlasterHUD)
		{
			BlasterHUD->AddAnnouncement();
			bHasAddAnnouncement = true;
		}
	}
}

void ABlasterPlayerController::OnRep_MatchState()
{
	if (MatchState == MatchState::WaitingToStart)
	{
		HandleWaitingToStart();
	}
	if (MatchState == MatchState::InProgress )
	{
		HandleMatchHasStarted();
	}
	else if (MatchState == MatchState::Cooldown)
	{
		HandleCooldown();
	}
}



void ABlasterPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(InPawn);
	if (BlasterCharacter)
	{
		SetHUDHealth(BlasterCharacter->GetHealth(), BlasterCharacter->GetMaxHealth());
	}
}


void ABlasterPlayerController::SetHUDTime()
{
	float TimeLeft = 0.f;

	uint32 SecondsLeft = FMath::CeilToInt32(MatchTime - GetServerTime());
	if (HasAuthority())
	{
		if (!IsValid(BlasterGameMode)) { BlasterGameMode = Cast<ABlasterGameMode>(UGameplayStatics::GetGameMode(this)); }
		if (BlasterGameMode)
		{
			SecondsLeft= FMath::CeilToInt(BlasterGameMode->GetCountdownTime()+ LevelStartingTime);
		}
	}
	if (CountdownInt != SecondsLeft)
	{
		if (MatchState == MatchState::WaitingToStart)
		{
			TimeLeft = WarmupTime - GetServerTime()+LevelStartingTime;
			SetHUDAnnouncementCountdown(TimeLeft);
		}
		if (MatchState == MatchState::InProgress)
		{
			TimeLeft= WarmupTime+MatchTime- GetServerTime() + LevelStartingTime;
			SetHUDMatchCountdown(TimeLeft);
		}
		if (MatchState == MatchState::Cooldown)
		{
			TimeLeft = CooldownTime+WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
			SetHUDAnnouncementCountdown(TimeLeft);
		}
		
	}
	CountdownInt = SecondsLeft;
}




void ABlasterPlayerController::SetHUDHealth(float Health, float MaxHealth)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->HealthBar && BlasterHUD->CharacterOverlap->HealthText)
	{
		const float HealthPercent = Health / MaxHealth;
		BlasterHUD->CharacterOverlap->HealthBar->SetPercent(HealthPercent);
		FString HealthText = FString::Printf(TEXT("%d/%d"),FMath::CeilToInt(Health) , FMath::CeilToInt(MaxHealth));
		BlasterHUD->CharacterOverlap->HealthText->SetText(FText::FromString(HealthText));
	}
	else
	{
		bInitializeHealth = true;
		HUDHealth = Health;
		HUDMaxHealth = MaxHealth;
	}
}
void ABlasterPlayerController::SetHUDShield(float Shield, float MaxShield)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->ShieldBar && BlasterHUD->CharacterOverlap->ShieldText)
	{
		const float ShieldPercent = Shield / MaxShield;
		BlasterHUD->CharacterOverlap->ShieldBar->SetPercent(ShieldPercent);
		FString ShieldText = FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Shield), FMath::CeilToInt(MaxShield));
		BlasterHUD->CharacterOverlap->ShieldText->SetText(FText::FromString(ShieldText));
	}
	else
	{
		bInitializeShield = true;
		HUDShield = Shield;
		HUDMaxShield = MaxShield;
	}

}
void ABlasterPlayerController::SetHUDScore(float Score)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->ScoreAmount)
	{
		FString ScoreText = FString::Printf(TEXT("%d"), FMath::FloorToInt(Score));
		BlasterHUD->CharacterOverlap->ScoreAmount->SetText(FText::FromString(ScoreText));
	}
	else
	{
		bInitializeScore = true;
		HUDScore = Score;
	}
}

void ABlasterPlayerController::SetHUDDefeats(int32 Defeats)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->DefeatsAmount)
	{
		FString DefeatsText = FString::Printf(TEXT("%d"), Defeats);
		BlasterHUD->CharacterOverlap->DefeatsAmount->SetText(FText::FromString(DefeatsText));
	}
	else
	{
		bInitializeDefeats = true;
		HUDDefeats = Defeats;
	}
}

void ABlasterPlayerController::SetHUDWeaponAmmo(int32 WeaponAmmo)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->WeaponAmmoAmount)
	{
		FString WeaponAmmoText = FString::Printf(TEXT("%d"), WeaponAmmo);
		BlasterHUD->CharacterOverlap->WeaponAmmoAmount->SetText(FText::FromString(WeaponAmmoText));
	}
	else
	{
		bInitializeWeaponAmmo = true;
		HUDWeaponAmmo = WeaponAmmo;
	}
}

void ABlasterPlayerController::SetHUDCarriedAmmo(int32 Ammo)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->CarriedAmmoAmount)
	{
		FString CarriedAmmoText = FString::Printf(TEXT("%d"), Ammo);
		BlasterHUD->CharacterOverlap->CarriedAmmoAmount->SetText(FText::FromString(CarriedAmmoText));
	}
	else
	{
		bInitializeCarriedAmmo = true;
		HUDCarriedAmmo = Ammo;
	}
}

void ABlasterPlayerController::SetHUDMatchCountdown(float CountdownTime)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->MatchCountdownText)
	{
		if (CountdownTime < 0.f)
		{
			BlasterHUD->CharacterOverlap->MatchCountdownText->SetText(FText());
			return;
		}
		int32 Minutes = FMath::FloorToInt32(CountdownTime / 60.0f);
		int32 Seconds = CountdownTime- Minutes* 60;
		FString CountdownText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
		BlasterHUD->CharacterOverlap->MatchCountdownText->SetText(FText::FromString(CountdownText));
	}
}

void ABlasterPlayerController::SetHUDAnnouncementCountdown(float CountdownTime)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->Announcement && BlasterHUD->Announcement->WarmupTimeText)
	{
		if (CountdownTime < 0.f)
		{
			BlasterHUD->Announcement->WarmupTimeText->SetText(FText::FromString(TEXT("00:00")));
			return;
		}
		int32 Minutes = FMath::FloorToInt32(CountdownTime / 60.0f);
		int32 Seconds = CountdownTime - Minutes * 60;
		FString CountdownText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
		BlasterHUD->Announcement->WarmupTimeText->SetText(FText::FromString(CountdownText));
	}
}

void ABlasterPlayerController::SetHUDGrenades(int32 Grenades)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap && BlasterHUD->CharacterOverlap->GrenadesText)
	{
		FString GreadesText = FString::Printf(TEXT("%02d"), Grenades);
		BlasterHUD->CharacterOverlap->GrenadesText->SetText(FText::FromString(GreadesText));
	}
	else
	{
		bInitializeGrenades = true;
		HUDGrenades = Grenades;
	}
}
//-----------------------------
void ABlasterPlayerController::HideTeamScores()
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap &&
		BlasterHUD->CharacterOverlap->BlueTeamScoreText&&
		BlasterHUD->CharacterOverlap->RedTeamScoreText&& 
		BlasterHUD->CharacterOverlap->DivideText)
	{
		BlasterHUD->CharacterOverlap->BlueTeamScoreText->SetText(FText());
		BlasterHUD->CharacterOverlap->RedTeamScoreText->SetText(FText());
		BlasterHUD->CharacterOverlap->DivideText->SetText(FText());
	}
}
void ABlasterPlayerController::InitTeamScores()
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap &&
		BlasterHUD->CharacterOverlap->BlueTeamScoreText &&
		BlasterHUD->CharacterOverlap->RedTeamScoreText &&
		BlasterHUD->CharacterOverlap->DivideText)
	{
		FString Zero("0");
		FString Spacer("|");
		BlasterHUD->CharacterOverlap->BlueTeamScoreText->SetText(FText::FromString(Zero));
		BlasterHUD->CharacterOverlap->RedTeamScoreText->SetText(FText::FromString(Zero));
		BlasterHUD->CharacterOverlap->DivideText->SetText(FText::FromString(Spacer));
	}
}
void ABlasterPlayerController::SetHUDRedTeamScore(int32 RedScore)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap &&
		BlasterHUD->CharacterOverlap->RedTeamScoreText)
	{
		FString ScoreText = FString::Printf(TEXT("%d"), RedScore);
		
		BlasterHUD->CharacterOverlap->RedTeamScoreText->SetText(FText::FromString(ScoreText));
	}
}
void ABlasterPlayerController::SetHUDBlueTeamScore(int32 BlueScore)
{
	if (!IsValid(BlasterHUD)) { BlasterHUD = Cast<ABlasterHUD>(GetHUD()); }
	if (BlasterHUD && BlasterHUD->CharacterOverlap &&
		BlasterHUD->CharacterOverlap->BlueTeamScoreText)
	{
		FString ScoreText = FString::Printf(TEXT("%d"), BlueScore);

		BlasterHUD->CharacterOverlap->BlueTeamScoreText->SetText(FText::FromString(ScoreText));
	}

}

void ABlasterPlayerController::OnRep_ShowTeamScores()
{
	if (bShowTeamScores)
	{
		InitTeamScores();
	}
	else
	{
		HideTeamScores();
	}
}



//----------------------------
// BlasterPlayerController.cpp
void ABlasterPlayerController::ResetHUDCache()
{
	// 1. 返回主菜单控件：如果旅行时菜单正开着，先关掉，恢复输入模式
	if (bReturnToMainMenuOpen && ReturnToMainMenu)
	{
		ReturnToMainMenu->MenuTearDown();
	}
	bReturnToMainMenuOpen = false;
	ReturnToMainMenu = nullptr;

	// 2. 指向上一局 HUD 和控件的指针
	BlasterHUD = nullptr;
	CharacterOverlap = nullptr;
	bHasAddAnnouncement = false;

	// 3. HUD 初始化前缓存的数值：不要把上一局的数据补写到新 HUD 上
	bInitializeHealth = false;
	bInitializeShield = false;
	bInitializeScore = false;
	bInitializeDefeats = false;
	bInitializeGrenades = false;
	bInitializeCarriedAmmo = false;
	bInitializeWeaponAmmo = false;

	// 4. 倒计时和 Ping 警告
	CountdownInt = 0;
	HighPingRunningTime = 0.f;
	PingAnimationRunningTime = 0.f;

	if (IsLocalController())
	{
		// 5. 新世界的时间从 0 开始，ClientServerDelta 已经过期，立即重新同步
		TimeSyncRunning = 0.f;
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());

		// 6. 重新获取比赛状态和时间，热身阶段会添加公告
		ServerCheckMatchState();
	}
}

void ABlasterPlayerController::HandleWaitingToStart()
{
	if (!IsLocalController()) return;

	if (!IsValid(BlasterHUD))
	{
		BlasterHUD = Cast<ABlasterHUD>(GetHUD());
	}
	if (BlasterHUD && !bHasAddAnnouncement)
	{
		BlasterHUD->AddAnnouncement();
		bHasAddAnnouncement = true;
	}
	// HUD 还没生成时什么都不做：新 HUD 的 BeginPlay → ResetHUDCache → ClientJoinMidgame 会补上
}