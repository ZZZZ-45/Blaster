// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Components/WidgetComponent.h"
#include "Blaster/BlasterTypes/TurningInPlace.h"
#include "Blaster/Interface/InteractWithCrosshairsInterface.h"
#include "Components/TimelineComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Sound/SoundCue.h"
#include "Blaster/BlasterTypes/CombatState.h"
#include "Blaster/BlasterTypes/Team.h"
#include "BlasterCharacter.generated.h"


DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLeftGame);


UCLASS()
class BLASTER_API ABlasterCharacter : public ACharacter, public IInteractWithCrosshairsInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ABlasterCharacter();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	UPROPERTY(ReplicatedUsing= OnRep_OverlappingWeapon)
	class AWeapon* OverlappingWeapon;
	bool bFinishedSwapping = false;
	virtual void PostInitializeComponents() override;

	virtual void OnRep_ReplicatedMovement() override;

	virtual void Destroyed() override;
	UPROPERTY(Replicated)
	bool bDisableGameplay=false;
	UFUNCTION(BlueprintImplementableEvent)
	void ShowSniperScopeWidget(bool bShowScope);
	//播放抛掷手雷弹的动画
	void PlayThrowGrenadeMontage();
	void UpdateHUDHealth();
	void UpdateHUDShield();
	void UpdateHUDAmmo();
	//生成默认武器
	void SpawnDefaultWeapon();
	//
	//延迟补偿盒体，命中盒体
	//
	UPROPERTY(EditAnywhere)
	class UBoxComponent* head;
	UPROPERTY(EditAnywhere)
	UBoxComponent* pelvis;
	UPROPERTY(EditAnywhere)
	UBoxComponent* spine_02;
	UPROPERTY(EditAnywhere)
	UBoxComponent* spine_03;
	UPROPERTY(EditAnywhere)
	UBoxComponent* upperarm_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* upperarm_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* lowerarm_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* lowerarm_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* hand_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* hand_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* backpack;
	UPROPERTY(EditAnywhere)
	UBoxComponent* blanket;
	UPROPERTY(EditAnywhere)
	UBoxComponent* thigh_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* thigh_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* calf_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* calf_r;
	UPROPERTY(EditAnywhere)
	UBoxComponent* foot_l;
	UPROPERTY(EditAnywhere)
	UBoxComponent* foot_r;
	UPROPERTY()
	TMap<FName, UBoxComponent*> HitCollisionBoxes;
	//--------------------------------------------------------------------------------
	void CrouchC();
	void UnCrouchC();
protected:
	void SetSpawnPoint();
	void OnPlayerStateInitialized();
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	//======================================input
	void Move(const FInputActionValue& Value);
	void Turn(const FInputActionValue& Value);
	void Equip();
	
	
	void Aim();
	//用于在Character中确定是否在瞄准
	bool bAim = false;//
	//------
	void Fire();
	void Reload();
	void FireReleased();
	void StopAim();
	void ThrowGrenade();
	//============================================
	void AimOffset(float DeltaTime);
	void CalculateAO_Pith();
	void SimProxiesTurn();
	virtual void Jump()override;
	void DropOrDestroyWeapon(AWeapon* Weapon);
	void DropOrDestroyAllWeapon();
	UFUNCTION()
	void ReceiveDamage(AActor* DamagedActor,
					   float Damage,
					   const UDamageType* DamageType,
					   class AController* InstigatorController,AActor* DamageCauser);
	//轮询所有相关类并初始化HUD
	void PollInit();
	void RotateInPlace(float DeltaTime);
	
private:
	UPROPERTY(VisibleAnywhere,Category="Camera")
	class USpringArmComponent* CameraBoom;
	UPROPERTY(VisibleAnywhere,Category = "Camera")
	class UCameraComponent* FollowCamera;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputMappingContext* IMC;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* TurnAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* EquipAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* CrouchAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* AimAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* FireAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ReloadAction;
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* ThrowGrenadeAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly,meta=(AllowPrivateAccess="true"))
	UWidgetComponent* OverheadWidget;
	//blaster组件
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	class UCombatComponent* Combat;
	UPROPERTY(VisibleAnywhere, meta = (AllowPrivateAccess = "true"))
	class UBuffComponent* Buff;
	UPROPERTY(VisibleAnywhere, meta = (AllowPrivateAccess = "true"))
	class ULagCompensationComponent* LagCompensation;
	//--------------------
	//
	//动画蒙太奇片段
	//
	UPROPERTY(EditAnywhere,Category="Combat")
	class UAnimMontage* FireWeaponMontage;
	UPROPERTY(EditAnywhere, Category = "Combat")
	class UAnimMontage* HitReactMontage;
	UPROPERTY(EditAnywhere, Category = "Combat")
	class UAnimMontage* ElimMontage;
	UPROPERTY(EditAnywhere, Category = "Combat")
	class UAnimMontage* ReloadMontage;
	UPROPERTY(EditAnywhere, Category = "Combat")
	class UAnimMontage* ThrowGrenadeMontage;
	UPROPERTY(EditAnywhere, Category = "Combat")
	class UAnimMontage* SwapMontage;

	UPROPERTY(EditAnywhere)
	float CameraThreshold = 200.f;

	UFUNCTION()
	void OnRep_OverlappingWeapon(AWeapon* LastWeapon);
	UFUNCTION(Server,Reliable)
	void ServerEquipPressed();

	float AO_Yaw;
	float InterpAO_Yaw;
	float AO_Pitch;
	FRotator StartingAimRotation;

	ETurningInPlace TurningInPlace;
	void TurnInPlace(float DeltaTime);

	void HideCameraIfCharacterClose();

	bool bRotateRootBone;
	float TurnThreshold = 0.5f;
	FRotator ProxyRotationLastFrame;
	FRotator ProxyRotation;
	float ProxyYaw;
	float TimeSinceLastMovementReplication;

	//
	//玩家健康值
	//
	UPROPERTY(EditAnywhere,Category="Player Stats")
	float MaxHealth = 100.f;
	UPROPERTY(ReplicatedUsing= OnRep_Health,VisibleAnywhere,Category = "Player Stats")
	float Health = 100.0f;
	UFUNCTION()
	void OnRep_Health(float LastHealth);
	//玩家死亡
	bool bElimmed = false;
	//
	// 玩家护盾值
	// 
	UPROPERTY(EditAnywhere, Category = "Player Stats")
	float MaxShield = 100.f;
	UPROPERTY(ReplicatedUsing = OnRep_Shield, VisibleAnywhere, Category = "Player Stats")
	float Shield = 100.0f;
	UFUNCTION()
	void OnRep_Shield(float LastShield);
	//玩家控制器
	class ABlasterPlayerController* BlasterPlayerController;
	FTimerHandle ElimTimer;
	UPROPERTY(EditAnywhere, Category = "Player Stats")
	float ElimDelay = 3.0f;
	void ElimTimerFinished();

	bool bLeftGame = false;

	
	//
	//溶解效果
	//
	UPROPERTY(VisibleAnywhere, Category = "Player Stats")
	UTimelineComponent* DissolveTimeline;
	FOnTimelineFloat DissolveTrack;
	UPROPERTY(EditAnywhere, Category = "Player Stats")
	UCurveFloat* DissolveCurve;
	UFUNCTION()
	void UpdateDissolveMaterial(float DissolveValue);
	void StartDissolve();
	//运行时可改变的材质实例
	UPROPERTY(VisibleAnywhere, Category = "Elim")
	UMaterialInstanceDynamic* DynamicDissolveMaterialInstance;
	//UE编辑器中绑定的材质实例
	UPROPERTY(VisibleAnywhere, Category = "Elim")
	UMaterialInstance* DissolveMaterialInstance;
	/*
	队伍的颜色
	*/
	UPROPERTY(EditAnywhere, Category = "Elim")
	UMaterialInstance* RedDissolveMatInst;
	UPROPERTY(EditAnywhere, Category = "Elim")
	UMaterialInstance* RedMaterial;
	UPROPERTY(EditAnywhere, Category = "Elim")
	UMaterialInstance* BlueissolveMatInst;
	UPROPERTY(EditAnywhere, Category = "Elim")
	UMaterialInstance* BlueMaterial;
	UPROPERTY(EditAnywhere, Category = "Elim")
	UMaterialInstance* OriginalMaterial;

	
	//
	//ElimBot
	//
	UPROPERTY(EditAnywhere, Category = "ElimBot")
	UNiagaraSystem* ElimBotEffect;
	UPROPERTY(VisibleAnywhere, Category = "ElimBot")
	UNiagaraComponent* ElimBotComponent;
	UPROPERTY(EditAnywhere, Category = "ElimBot")
	USoundCue* ElimBotSound;
	UPROPERTY()
	class ABlasterPlayerState* BlasterPlayerState;
	//领先特效
	UPROPERTY(EditAnywhere, Category = "ElimBot")
	UNiagaraSystem* CrownSystem;
	UPROPERTY(VisibleAnywhere, Category = "ElimBot")
	UNiagaraComponent* CrownComponent;
	//
	//Grenade
	//
	UPROPERTY(EditAnywhere)
	UStaticMeshComponent* AttachedGrenade;
	//
	//默认武器
	//
	UPROPERTY(EditAnywhere,Category="DefaultWeapon")
	TSubclassOf<AWeapon> DefaultWeaponClass;

	UPROPERTY()
	class ABlasterGameMode* BlasterGameMode;

	

public:	
	bool IsHoldingTheFlag();
	virtual void PossessedBy(AController* NewController) override;
	/*
	队伍的颜色函数
	*/
	void SetTeamColor(ETeam Team);

	// Called every frame
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	void SetOverlappingWeapon(AWeapon* Weapon);
	bool IsWeaponEquipped();
	bool IsAiming();
	FORCEINLINE float GetAO_Yaw()const { return AO_Yaw; }
	FORCEINLINE float GetAO_Pitch()const { return AO_Pitch; }
	AWeapon* GetEquippedWeapon()const;
	FORCEINLINE ETurningInPlace GetTurningInPlace()const {return TurningInPlace;}

	void PlayFireMontage(bool IsAim);
	void PlayElimMontage();
	void PlayReloadMontage();
	void PlaySwapMontage();

	FVector GetHitTarget() const;
	FORCEINLINE UCameraComponent* GetFollowCamera()const { return FollowCamera; }
	void PlayHitReactMontage();
	
	FORCEINLINE bool ShouldRotateRootBone() { return bRotateRootBone; }
	FORCEINLINE bool IsElimmed() { return bElimmed; }
	float CalculateSpeed();
	//玩家死亡
	UFUNCTION(NetMulticast,Reliable)
	void MulticastElim(bool bPlayerLeftGame);

	void Elim(bool bPlayerLeftGame);
	FORCEINLINE float GetHealth()const { return Health; }
	FORCEINLINE void SetHealth(float Amount){ Health=Amount; }
	FORCEINLINE float GetMaxHealth()const { return MaxHealth; }
	FORCEINLINE float GetShield()const { return Shield; }
	FORCEINLINE void SetShield(float Amount) { Shield = Amount; }
	FORCEINLINE float GetMaxShield()const { return MaxShield; }
	ECombatState GetCombatState();
	FORCEINLINE UCombatComponent* GetCombat()const { return Combat; }
	FORCEINLINE UBuffComponent* GetBuff()const { return Buff; }
	FORCEINLINE bool GetDisableGameplay()const { return bDisableGameplay; }
	FORCEINLINE UAnimMontage* GetReloadMontage()const { return ReloadMontage; }
	FORCEINLINE UStaticMeshComponent* GetAttachedGrenade()const { return AttachedGrenade; }
	bool IsLocallyReloading();
	
	FORCEINLINE ULagCompensationComponent* GetLagCompensation()const { return LagCompensation; }

	//离开游戏
	UFUNCTION(Server, Reliable)
	void ServerLeaveGame();
	//通过点击返回主菜单按钮时会调用这个委托的广播，通知BlasterCharacter离开游戏
	FOnLeftGame OnLeftGame;

	//领先特效多播
	UFUNCTION(NetMulticast,Reliable)
	void MulticastGainedTheLead();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastLostTheLead();
	ETeam GetTeam();

	void SetHoldingTheFlag(bool bHolding);
	//-------------------------------
	
	void UpdateTeamWalls();
	
	
};
