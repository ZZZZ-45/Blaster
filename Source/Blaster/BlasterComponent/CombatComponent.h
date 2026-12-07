// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SphereComponent.h"
#include "Blaster/HUD/BlasterHUD.h"
#include "Blaster/Weapon/WeaponTypes.h"
#include "Blaster/BlasterTypes/CombatState.h"
#include "CombatComponent.generated.h"



UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BLASTER_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UCombatComponent();
	friend class ABlasterCharacter;
	void EquipWeapon(class AWeapon* WeaponToEquip);
	void SwapWeapons();
	void DropEquippedWeapon();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable)
	void FinishReloading();
	UFUNCTION(BlueprintCallable)
	void ShotgunShellReload();
	UFUNCTION(BlueprintCallable)
	void FinishSWap();
	UFUNCTION(BlueprintCallable)
	void FinishSWapAttachWeapon();

	void Fire(bool bPressed);
	//抛掷手雷
	void ThrowGrenade();
	UFUNCTION(Server, Reliable)
	void ServerThrowGrenade();
	UFUNCTION(BlueprintCallable)
	void ThrowGrenadeFinished();
	UFUNCTION(BlueprintCallable)
	void LaunchGrenade();
	UFUNCTION(Server, Reliable)
	void ServerLaunchGrenade(const FVector_NetQuantize& Target);
	//
	//拾取
	//
	void PickupAmmo(EWeaponType WeaponType,int32 Ammo);

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	void SetAiming(bool bIsAiming);

	UFUNCTION(Server,Reliable)
	void ServerSetAiming(bool bIsAiming);
	//----------武器装备
	UFUNCTION()
	void OnRep_EquippedWeapon();
	UFUNCTION()
	void OnRep_SecondaryWeapon();
	//------------------------------
	UFUNCTION(Server, Reliable,WithValidation)
	void ServerFire(const FVector_NetQuantize& TraceHitTarget,float FireDelay);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastFire(const FVector_NetQuantize& TraceHitTarget);
	UFUNCTION(Server, Reliable,WithValidation)
	void ServerShotgunFire(const TArray< FVector_NetQuantize>& TraceHitTargets, float FireDelay);
	UFUNCTION(NetMulticast, Reliable)
	void MulticastShotgunFire(const TArray< FVector_NetQuantize>& TraceHitTargets);
	//------------------
	UFUNCTION(Server, Reliable)
	void ServerReload();

	void HandleReload();
	void TraceUnderCrosshairs(FHitResult& TraceHitResult);

	void SetHUDCrosshairs(float DeltaTime);
	

	//
	//自动开火
	//
	FTimerHandle FireTimer;
	bool bCanFire=true;
	void IsFire();
	void FireProjectileWeapon();
	void FireHitScanWeapon();
	void FireShotgun();
	void LocalFire(const FVector_NetQuantize& TraceHitTarget);
	void ShotgunLocalFire(const TArray<FVector_NetQuantize>& TraceHitTargets);
	void StartFireTimer();
	void FireTimerFinished();
	bool CanFire();
	//
	//装填弹药
	//
	int32 AmountToReload();
	//
	//装备武器提取的函数

	void AttachActorToRightHand(AActor* ActorToAttach);
	void AttachActorToLeftHand(AActor* ActorToAttach);
	void AttachActorToBackpack(AActor* ActorToAttach);
	void AttachFlagToLeftHand(AWeapon* Flag);
	void UpdateCarriedAmmo();
	void PlayEquipWeaponSound(AWeapon* WeaponToEquip);
	void ReloadEmptyWeapon();

	//显示或隐藏手雷弹
	void ShowAttachedGrenade(bool bShowGrenade);
	//生成的抛弃手雷类
	UPROPERTY(EditAnywhere)
	TSubclassOf<class AProjectile> GrenadeClass;

	void EquipPrimaryWeapon(AWeapon* WeaponToEquip);
	void EquipSecondaryWeapon(AWeapon* WeaponToEquip);
private:
	class ABlasterCharacter* Character;
	class ABlasterPlayerController* Controller;
	class ABlasterHUD* HUD;
	//装备的武器
	UPROPERTY(ReplicatedUsing= OnRep_EquippedWeapon)
	class AWeapon* EquippedWeapon;
	UPROPERTY(ReplicatedUsing = OnRep_SecondaryWeapon)
	AWeapon* SecondaryWeapon;
	//-------------------------
	UPROPERTY(ReplicatedUsing= OnRep_Aiming)
	bool bAiming=false;
	bool bAimBottonPressed = false;
	UFUNCTION()
	void OnRep_Aiming();
	UPROPERTY(EditAnywhere)
	float BaseWalkSpeed;
	UPROPERTY(EditAnywhere)
	float AimWalkSpeed;
	//是否开火
	bool bFire;
	//
	//HUD和界面准心
	//
	float CrosshairVelocityFactor;
	float CrosshairInAirFactor;

	float CrosshairAimFactor;
	float CrosshairShootingFactor;
	FVector HitTarget;

	//
	//瞄准与视野
	//
	//不瞄准时的视野在开始时设为相机的基础视野或FOV
	float DefaultFOV;
	UPROPERTY(EditAnywhere,Category="Combat")
	float ZoomedFOV = 30.F;
	UPROPERTY(EditAnywhere, Category = "Combat")
	float ZoomInterpSpeed = 20.0f;

	float CurrentFOV;
	void InterpFOV(float DeltaTime);

	//
	FHUDPackafe HUDPackafe;
	//携带弹药对于当前装备的武器
	UPROPERTY(ReplicatedUsing= OnRep_CarriedAmmo)
	int32 CarriedAmmo;
	UFUNCTION()
	void OnRep_CarriedAmmo();
	UPROPERTY(EditAnywhere)
	int32 MaxCarriedAmmo = 200;
	//
	//携带的各式武器弹药数
	//
	TMap<EWeaponType, int32> CarriedAmmoMap;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingARAmmo =45;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingRocketAmmo = 10;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingPistolAmmo = 25;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingSubmachineGunAmmo = 55;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingShotgunAmmo = 16;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingSniperAmmo = 10;
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 StartingGrenadeAmmo = 15;
	UPROPERTY(ReplicatedUsing= OnRep_Grenades,EditAnywhere, Category = "Combat")
	int32 Grenades = 2;
	UFUNCTION()
	void OnRep_Grenades();
	void UpdateHUDGrenades();
	UPROPERTY(EditAnywhere, Category = "Combat")
	int32 MaxGrenades = 4;

	void InitializeCarriedAmmo();
	//----------------------------------------
	UPROPERTY(ReplicatedUsing = OnRep_CombatState)
	ECombatState CombatState=ECombatState::ECS_Unoccupied;
	UFUNCTION()
	void OnRep_CombatState();

	

public:	
	//是否手握旗帜
	UPROPERTY(ReplicatedUsing = OnRep_HoldingTheFlag)
	bool bHoldingTheFlag = false;
	//用于调用该旗帜的销毁函数
	class AWeapon* Flag;
	UFUNCTION()
	void OnRep_HoldingTheFlag();


	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void Reload();
		
	void UpdateAmmoValues();
	//专属于霰弹枪的换弹逻辑
	void UpdateShotgunAmmoValues();
	void JumpToShotgunEnd();

	FORCEINLINE int32 GetGrenades()const { return Grenades; }
	
	bool ShouldSwapWeapons();

	bool bLocallyReloading = false;

};
