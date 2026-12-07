// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Blaster/PlayerController/BlasterPlayerController.h"
#include "WeaponTypes.h"
#include "Blaster/BlasterTypes/Team.h"
#include "Weapon.generated.h"

UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	EWS_Initial UMETA(DisplayName="Initial State"),
	EWS_Equipped UMETA(DisplayName = "Equipped"),
	EWS_EquippedSecondary UMETA(DisplayName = "EquippedSecondary"),
	EWS_Dropped UMETA(DisplayName = "Dropped"),

	EWS_MAX UMETA(DisplayName = "DefaultMAX")
};
UENUM(BlueprintType)
enum class EFireType :uint8
{
	EFT_HitScan UMETA(DisplayName = "HitScan Weapon"),
	EFT_Projectile UMETA(DisplayName = "Projectile Weapon"),
	EFT_Shotgun UMETA(DisplayName = "Shotgun Weapon "),

	EFT_MAX UMETA(DisplayName = "MAX")
};

UCLASS()
class BLASTER_API AWeapon : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeapon();
	void ShowPickupWidget(bool bShowWidget);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Fire(const FVector& HitTarget);
	UPROPERTY()
	ABlasterCharacter* BlasterCharacter;
	UPROPERTY()
	ABlasterPlayerController* BlasterPlayerContoller;
	//
	//武器准心纹理
	//
	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	class UTexture2D* CrosshairsCenter;
	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsLeft;
	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsRight;
	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsTop;
	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsBottom;
	//
	//自动开火
	//
	UPROPERTY(EditAnywhere, Category = "Combat")
	float FireDelay = 0.15f;
	UPROPERTY(EditAnywhere, Category = "Combat")
	bool bAutomatic = true;
	//
	//丢弃武器
	//
	virtual void Dropped();
	//添加武器弹药
	void AddAmmo(int32 AmmoToAdd);
	//
	//拾取武器音效
	//
	UPROPERTY(EditAnywhere, Category = "Combat")
	USoundCue* EquipSound;
	//
	//启用或禁用自定义深度
	//
	void EnableCustomDepth(bool Enable);
	bool bDestroyWeapon = false;
	UPROPERTY(EditAnywhere, Category = "Weapon")
	EFireType FireType;
	//开启命中武器散射
	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	bool bUseScatter = false;
	//
	//带散射的追踪结束位置
	//
	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float DistanceToSphere = 800.f;
	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float SphereRadius = 75.f;
	FVector TraceEndWithScatter(const FVector& HitTarget);
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void OnWeaponStateSet();
	virtual void OnEquipped();
	virtual void OnDropped();
	virtual void OnEquippedSecondary();
	UFUNCTION()
	virtual void OnSphereOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	virtual void OnSphereEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);
	//伤害值
	UPROPERTY(EditAnywhere)
	float Damage = 20.f;
	//爆头伤害值
	UPROPERTY(EditAnywhere)
	float HeadShotDamage = 40.f;
	//是否开启武器伤害延迟判断
	UPROPERTY(Replicated,EditAnywhere)
	bool bUseServerSideRewind = false;
	UFUNCTION()
	void OnPingTooHigh(bool bPingTooHigh);

private:
	UPROPERTY(EditAnywhere,Category="Weapon Properties")
	USkeletalMeshComponent* WeaponMesh;
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	USphereComponent* AreaSphere;

	UPROPERTY(ReplicatedUsing = OnRep_WeaponState, VisibleAnywhere, Category = "Weapon Properties")
	EWeaponState WeaponState;

	UFUNCTION()
	void OnRep_WeaponState();
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	UWidgetComponent* PickupWidget;
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	class UAnimationAsset* FireAnimation;
	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	TSubclassOf<class ACasing> CasingClass;

	//
	//瞄准时的变焦视野
	//
	UPROPERTY(EditAnywhere)
	float ZoomedFOV = 30.F;

	UPROPERTY(EditAnywhere)
	float ZoomInterpSpeed = 20.F;
	//
	//弹药数量
	//
	UPROPERTY(EditAnywhere)
	int32 Ammo;
	//未处理的服务器请求数量，对应弹药更新，在消耗弹药轮次中递增，返回请求中递减在ClientUpdateAmmo中
	int32  Sequence = 0;
	UFUNCTION(Client,Reliable)
	void ClientUpdateAmmo(int32 ServerAmmo);
	UFUNCTION(Client, Reliable)
	void ClientAddAmmo(int32 AmmoToAdd);
	UPROPERTY(EditAnywhere)
	int32 MagCapacity;
	UFUNCTION()
	void SpendRound();
	
	UPROPERTY(EditAnywhere)
	EWeaponType WeaponType;
	UPROPERTY(EditAnywhere)
	ETeam Team;
public:	
	// Called every frame
	//virtual void Tick(float DeltaTime) override;
	virtual void OnRep_Owner() override;
	void SetHUDAmmo();
	void SetWeaponState(EWeaponState State);
	FORCEINLINE USphereComponent* GetAreaSphere()const { return AreaSphere; }
	FORCEINLINE UWidgetComponent* GetPickupWidget()const { return PickupWidget; }
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh()const { return WeaponMesh; }
	FORCEINLINE float GetZoomedFOV()const { return ZoomedFOV; }
	FORCEINLINE float GetZoomInterpSpeed()const { return ZoomInterpSpeed; }
	bool IsEmpty();
	bool IsFull();
	FORCEINLINE EWeaponType GetEWeaponType()const {return WeaponType;}
	FORCEINLINE int32 GetAmmo()const { return Ammo; }
	FORCEINLINE int32 GetMagCapacity()const { return MagCapacity; }
	FORCEINLINE float GetDamage()const { return Damage; }
	FORCEINLINE float GetHeadShotDamage()const { return HeadShotDamage; }
	FORCEINLINE ETeam GetTeam()const { return Team; }
};
