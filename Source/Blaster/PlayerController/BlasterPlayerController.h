// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BlasterPlayerController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHighPingDelegate, bool, bPingTooHigh);

/**
 * 
 */
UCLASS()
class BLASTER_API ABlasterPlayerController : public APlayerController
{
	GENERATED_BODY()
public:

	
	UPROPERTY(EditAnywhere, Category = "Input")
	class UInputMappingContext* IMC;
	UPROPERTY(EditAnywhere, Category = "Input")
	class UInputAction* OutAction;
	


	
	FHighPingDelegate HighPingDelegate;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void SetHUDHealth(float Health, float MaxHealth);
	void SetHUDShield(float Shield, float MaxShield);
	void SetHUDScore(float Score);
	void SetHUDDefeats(int32 Defeats);
	void SetHUDWeaponAmmo(int32 WeaponAmmo);
	void SetHUDCarriedAmmo(int32 Ammo);
	void SetHUDMatchCountdown(float CountdownTime);
	void SetHUDAnnouncementCountdown(float CountdownTime);
	void SetHUDGrenades(int32 Grenades);
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaTime)override;

	void CheckTimeSync(float DeltaTime);

	virtual float GetServerTime();//与服务器始终同步
	virtual void ReceivedPlayer() override;//尽快的与服务端始终同步
	void OnMatchStateSet(FName State,bool bTeamMatch=false);

	void HandleMatchHasStarted(bool bTeamMatch = false);

	void HandleCooldown();
	//服务器时间同步
	float SingleTripTime=0;
	//--------
	//广播击杀信息
	void BroadcastElim(APlayerState* Attacker, APlayerState* Victim);
	//队伍得分----------
	void HideTeamScores();
	void InitTeamScores();
	void SetHUDRedTeamScore(int32 RedScore);
	void SetHUDBlueTeamScore(int32 BlueScore);
	//---------------------
protected:
	UFUNCTION(Client,Reliable)
	void ClientElimAnnouncement(APlayerState* Attacker, APlayerState* Victim);

	virtual void BeginPlay() override;
	//用于绑定动作
	virtual void SetupInputComponent() override;
	void SetHUDTime();
	//
	//平衡同步客户端与服务器端之间的时间
	// 
	//请求当前服务器时间，传入客户端发送请求的时间
	UFUNCTION(Server,Reliable)
	void ServerRequestServerTime(float TimeOfClientRequest);
	//当前服务器时间到客户端对ServerRequestServerTime做出响应
	UFUNCTION(Client, Reliable)
	void ClientReportServerTime(float TimeOfClientRequest, float TimeOfServerReceivedClientRequest);
	//客户端和服务器的时间差
	float ClientServerDelta = 0.0f;
	UPROPERTY(EditAnywhere,Category="Time")
	float TimeSyncFrequency = 5.0f;
	float TimeSyncRunning = 0.0f;

	void PollInit();
	UFUNCTION(Server,Reliable)
	void ServerCheckMatchState();
	UFUNCTION(Client, Reliable)
	void ClientJoinMidgame(FName StateOfMatch, float Warmup, float Match, float LevelStarting,float Cooldown);
	//显示ping部件
	void HightPingWarning();
	void StopHightPingWarning();
	void CheckPing(float DeltaTime);

	//输入操作绑定函数
	void ShowReturnToMainMenu();
	//是否显示队伍比分用于团队模式
	UPROPERTY(ReplicatedUsing= OnRep_ShowTeamScores)
	bool bShowTeamScores = false;
	UFUNCTION()
	void OnRep_ShowTeamScores();

	FString GetInfoText(const TArray<class ABlasterPlayerState*>& Players);
	FString GetTeamsInfoText(class ABlasterGameState* BlasterGameState);
private:
	//输入操作的函数使用的参数
	//
	UPROPERTY(EditAnywhere,Category="HUD")
	TSubclassOf<class UReturnToMainMenu> ReturnToMainMenuWidget;
	UPROPERTY()
	class UReturnToMainMenu* ReturnToMainMenu;
	bool bReturnToMainMenuOpen = false;
	//
	UPROPERTY()
	class ABlasterHUD* BlasterHUD;
	UPROPERTY()
	class ABlasterGameMode* BlasterGameMode;
	//比赛时间
	float WarmupTime = 0.f;
	float LevelStartingTime = 0.0f;
	float MatchTime = 0.f;
	float CooldownTime = 0.f;
	uint32 CountdownInt=0;
	UPROPERTY(ReplicatedUsing= OnRep_MatchState)
	FName MatchState;
	UFUNCTION()
	void OnRep_MatchState();
	UPROPERTY()
	class UCharacterOverlap* CharacterOverlap;
	
	float HUDHealth;
	bool bInitializeHealth = false;
	float HUDMaxHealth;
	float HUDScore;
	bool bInitializeScore = false;
	int32 HUDDefeats;
	bool bInitializeDefeats = false;
	int32 HUDGrenades;
	bool bInitializeGrenades = false;
	float HUDShield;
	bool bInitializeShield = false;
	float HUDMaxShield;
	float HUDCarriedAmmo;
	bool bInitializeCarriedAmmo = false;
	float HUDWeaponAmmo;
	bool bInitializeWeaponAmmo = false;

	bool bHasAddAnnouncement = false;
	
	float HighPingRunningTime = 0.f;
	//延迟ping警告显示时间
	UPROPERTY(EditAnywhere)
	float HighPingDuration = 5.0f;
	float PingAnimationRunningTime = 0.f;
	//检测Ping频率
	UPROPERTY(EditAnywhere)
	float CheckPingFrequency = 20.0f;
	UFUNCTION(Server,Reliable)
	void ServerReportPingStatus(bool bHitPing);
	//高延迟阈值,默认50.f;
	UPROPERTY(EditAnywhere)
	float HighPingThreshold = 50.f;

public:
	void SetReturnToMainMenuOpen(bool Continue) { bReturnToMainMenuOpen = Continue; }
	void HandleWaitingToStart();   // 新增
	//重置HUD缓存
	void ResetHUDCache();


};
