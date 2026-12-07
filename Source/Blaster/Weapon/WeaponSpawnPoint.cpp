// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponSpawnPoint.h"
#include "Weapon.h"
// Sets default values
AWeaponSpawnPoint::AWeaponSpawnPoint()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

}

// Called when the game starts or when spawned
void AWeaponSpawnPoint::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())   // 只在服务器上生成和计时
	{
		SpawnWeapon();                      // 开局先生成一把（不需要的话删掉这行）
		StartSpawnWeaponTimer(nullptr);     // 开始第一次计时
	}
}

void AWeaponSpawnPoint::SpawnWeapon()
{
	UWorld* World = GetWorld();
	const int32 NumWeaponClasses = WeaponClasses.Num();
	if (!World || NumWeaponClasses == 0) return;

	const int32 Selection = FMath::RandRange(0, NumWeaponClasses - 1);
	if (!WeaponClasses[Selection]) return;   // 数组中有空项时跳过

	WeaponItem = World->SpawnActor<AWeapon>(WeaponClasses[Selection], GetActorTransform());
}

void AWeaponSpawnPoint::StartSpawnWeaponTimer(AActor* DestroyedActor)
{
	UWorld* World = GetWorld();
	if (!World) return;

	const float SpawnTime = FMath::RandRange(SpawnWeaponTimeMin, SpawnWeaponTimeMax);   // 60~120 秒
	World->GetTimerManager().SetTimer(
		SpawnWeaponTimer,
		this,
		&AWeaponSpawnPoint::SpawnWeaponTimerFinished,
		SpawnTime
	);
}

void AWeaponSpawnPoint::SpawnWeaponTimerFinished()
{
	if (!HasAuthority()) return;

	SpawnWeapon();                    // 不管上一把有没有被捡走，直接生成
	StartSpawnWeaponTimer(nullptr);   // 重新随机下一次的间隔

}