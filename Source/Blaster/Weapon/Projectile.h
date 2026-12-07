// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "Sound/SoundCue.h"
#include "NiagaraSystemInstance.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Projectile.generated.h"

UCLASS()
class BLASTER_API AProjectile : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AProjectile();
	//
	//用于服务器端回放
	UPROPERTY(EditAnywhere)
	bool bUseServerSideRewind = false;
	FVector_NetQuantize TraceStatrt;
	FVector_NetQuantize100 InitialVelocity;
	//初始速度用于预测轨迹
	UPROPERTY(EditAnywhere)
	float InitialSpeed = 15000.f;
	//紧用于手雷和火箭弹
	UPROPERTY(EditAnywhere)
	float Damage = 20.f;
	//手雷和火箭弹无需设置该值
	UPROPERTY(EditAnywhere)
	float HeadShotDamage = 40.f;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	void StartDestroyTimer();
	void DestroyTimerFinished();
	UPROPERTY(EditAnywhere)
	class UNiagaraSystem* Impact;
	UPROPERTY(EditAnywhere)
	class USoundCue* ImpactSound;
	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComp,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);
	UPROPERTY(EditAnywhere)
	class UBoxComponent* CollisionBox;
	virtual void Destroyed()override;
	
	UPROPERTY(VisibleAnywhere)
	class UProjectileMovementComponent* ProjectileMovementComponent;
	//
	UPROPERTY(EditAnywhere)
	UNiagaraSystem* TrailSystem;
	UPROPERTY()
	UNiagaraComponent* TrailNiagaraComponent;
	void SpawnTrailSystem();
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* ProjectiletMesh;
	void ExplodeDamage();

private:
	
	
	UPROPERTY(EditAnywhere)
	class UNiagaraSystem* Tracer;

	class UNiagaraComponent* TracerComponent;
	//
	FTimerHandle DestroyTimer;
	UPROPERTY(EditAnywhere)
	float DestroyTime = 3.f;
	//范围爆炸参数
	UPROPERTY(EditAnywhere, Category = "Damage")
	float MinDamage = 10.F;
	UPROPERTY(EditAnywhere, Category = "Damage")
	float InsideRadius = 200.F;
	UPROPERTY(EditAnywhere, Category = "Damage")
	float OuterRadius = 500.F;
	//衰减
	UPROPERTY(EditAnywhere, Category = "Damage")
	float Falloff = 1.F;


	

};
