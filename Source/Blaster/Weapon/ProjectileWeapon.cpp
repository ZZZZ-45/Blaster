// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectileWeapon.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Projectile.h"
#include "Blaster/BlasterComponent/LagCompensationComponent.h"

void AProjectileWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);
	
	APawn* InstigatorPawn = Cast<APawn>(GetOwner());
	const USkeletalMeshSocket* MuzzleFlashSocket=GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));
	UWorld* World = GetWorld();
	if (!InstigatorPawn) return;
	if (MuzzleFlashSocket && World)
	{
		FTransform SocketTransform=MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		//到准心的位置
		FVector ToTarget = HitTarget - SocketTransform.GetLocation();
		FRotator TargetRotation = ToTarget.Rotation();

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = GetOwner();
		SpawnParameters.Instigator = InstigatorPawn;
		AProjectile* SpawnedProjectile = nullptr;

		if (bUseServerSideRewind)
		{
			if (InstigatorPawn->HasAuthority())// 服务器
			{
				if (InstigatorPawn->IsLocallyControlled())// 主机开火：复制投射物，服务器直接造成伤害
				{
					if (!ProjectileClass) return;
					SpawnedProjectile=World->SpawnActor<AProjectile>(ProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParameters);
					if (!SpawnedProjectile) return;
					SpawnedProjectile->bUseServerSideRewind = false;
					SpawnedProjectile->Damage = Damage;
					SpawnedProjectile->HeadShotDamage = HeadShotDamage;
				}
				else// 远程客户端开火的服务器副本：只做表现，伤害交给 SSR
				{
					if (!ServerSideRewindProjectileClass) return;
					SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParameters);
					if (!SpawnedProjectile) return;
					SpawnedProjectile->bUseServerSideRewind = true;

				}
			}
			else//// 客户端
			{
				if (!ServerSideRewindProjectileClass) return;
				SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParameters);
				if (!SpawnedProjectile) return;

				if (InstigatorPawn->IsLocallyControlled())//客户端本地控制生成非复制投射物，使用SSR
				{
					//SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParameters);
					SpawnedProjectile->bUseServerSideRewind = true;
					SpawnedProjectile->TraceStatrt = SocketTransform.GetLocation();
					SpawnedProjectile->InitialVelocity = SpawnedProjectile->GetActorForwardVector() * SpawnedProjectile->InitialSpeed;
					SpawnedProjectile->Damage = Damage;
					SpawnedProjectile->HeadShotDamage = HeadShotDamage;
				}
				else//客户端不是本地控制生成非复制投射物，无服务端回滚即不使用SSR
				{
					
					SpawnedProjectile->bUseServerSideRewind = false;

				}
			}
		}
		else// 武器不使用 SSR：只有服务器生成复制投射物
		{
			if (InstigatorPawn->HasAuthority() && ProjectileClass)
			{
				SpawnedProjectile=World->SpawnActor<AProjectile>(
					ProjectileClass,
					SocketTransform.GetLocation(),
					TargetRotation,
					SpawnParameters
				);
				if (!SpawnedProjectile) return;
				SpawnedProjectile->bUseServerSideRewind = false;
				SpawnedProjectile->Damage = Damage;
				SpawnedProjectile->HeadShotDamage = HeadShotDamage;
			}
			
		}
	}
}
