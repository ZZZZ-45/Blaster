// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LagCompensationComponent.generated.h"

USTRUCT(BlueprintType)
struct FServerSideRewingResult
{
	GENERATED_BODY()
	UPROPERTY()
	bool bHitConfirmed=false;
	UPROPERTY()
	bool bHeadShot=false;

};

USTRUCT(BlueprintType)
struct FShotgunServerSideRewingResult
{
	GENERATED_BODY()
	//映射命中角色到命中次数
	UPROPERTY()
	TMap<ABlasterCharacter*, uint32> HeadShots;
	UPROPERTY()
	TMap<ABlasterCharacter*, uint32> BodyShots;

};


USTRUCT(BlueprintType)
struct FBoxInformation
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Location;
	UPROPERTY()
	FRotator Rotation;
	UPROPERTY()
	FVector BoxExtent;
};


USTRUCT(BlueprintType)
struct FFramePackage
{
	GENERATED_BODY()

	UPROPERTY()
	float Time=0.f;
	UPROPERTY()
	TMap<FName, FBoxInformation> HitBoxInfo;
	UPROPERTY()//用于霰弹枪，别的不管
	ABlasterCharacter* Character = nullptr;

};


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BLASTER_API ULagCompensationComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	ULagCompensationComponent();
	friend class ABlasterCharacter;
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	void ShowFramePackage(const FFramePackage& Package,const FColor& Color);
	//服务器端回带，用于命中扫描武器
	FServerSideRewingResult ServerSidRewind(
		class ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize& HitLocation, 
		float HitTime
		);
	//
	//用于Projectile武器的服务器端倒带
	//
	FServerSideRewingResult ProjectileServerSidRewind(
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize100& InitialVelocity,
		float HitTime);
	
	//用于命中扫描武器
	UFUNCTION(Server,Reliable)
	void ServerScoreReques(
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize& HitLocation,
		float HitTime,
		class AWeapon* DamageCauser
	);
	//用于Projectile武器
	UFUNCTION(Server, Reliable)
	void ProjectileServerScoreReques(
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize100& InitialVelocity,
		float HitTime,
		class AWeapon* DamageCauser
	);
	//霰弹枪分数请求
	UFUNCTION(Server, Reliable)
	void ShotgunServerScoreReques(
		const TArray<ABlasterCharacter*>& HitCharacters,
		const FVector_NetQuantize& TraceStart,
		const TArray<FVector_NetQuantize>& HitLocations,
		float HitTime,
		class AWeapon* DamageCauser);
	//
	//留给霰弹枪专用
	//
	
	FShotgunServerSideRewingResult ShotgunServerSideRewind(
		const TArray<ABlasterCharacter*>& HitCharacters,
		const FVector_NetQuantize& TraceStart,
		const TArray<FVector_NetQuantize>& HitLocations,
		float HitTime);
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	void SaveFramePackage(FFramePackage& Package);
	FFramePackage InterpBetweenFrame(const FFramePackage& OlderFrame, const FFramePackage& YoungerFrame,float HitTime);
	void CacheBoxPositions(ABlasterCharacter* HitCaracter, FFramePackage& OutFramePackage);
	void MoveBoxes(ABlasterCharacter* HitCaracter, const FFramePackage& Package);
	void ResetHitBoxes(ABlasterCharacter* HitCaracter, const FFramePackage& Package);
	void EnableCharacterMeshCollision(ABlasterCharacter* HitCaracter, ECollisionEnabled::Type CollisionEnabled);
	//保存帧包
	void SaveFramePackage();
	//回滚命中盒子
	FFramePackage GetFrameToCheck(ABlasterCharacter* HitCharacter, float HitTime);
	//用于命中扫描武器
	FServerSideRewingResult ConfirmHit(
		const FFramePackage& Package,
		ABlasterCharacter* HitCaracter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize& HitLocation);
	//用于Projectile武器
	FServerSideRewingResult ProjectileConfirmHit(
		const FFramePackage& Package,
		ABlasterCharacter* HitCaracter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize100& InitialVelocity,
		float HitTime);
	//用于霰弹枪武器
	FShotgunServerSideRewingResult ShotgunConfirmHit(
		const TArray<FFramePackage>& FramePackages,
		const FVector_NetQuantize& TraceStart,
		const TArray<FVector_NetQuantize>& HitLocations);
	
private:
	UPROPERTY()
	ABlasterCharacter* Character;
	UPROPERTY()
	class ABlasterPlayerController* Controller;
	
	TDoubleLinkedList<FFramePackage> FrameHistory;
	//服务器倒带时间，回档时间推荐1秒
	UPROPERTY(EditAnywhere)
	float MaxRecordTime = 1.f;

public:	
	

		
};
