// Fill out your copyright notice in the Description page of Project Settings.


#include "Shotgun.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Blaster/BlasterComponent/LagCompensationComponent.h"

void AShotgun::FireShotgun(const TArray<FVector_NetQuantize>& HitTargets)
{
	AWeapon::Fire(FVector());
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)return;
	AController* InstigatorController = OwnerPawn->Controller;
	const USkeletalMeshSocket* MzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if (MzzleFlashSocket)
	{
		const FTransform SocketTransform = MzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		const FVector Start = SocketTransform.GetLocation();
		//映射命中角色到命中次数
		TMap<ABlasterCharacter*, uint32> HitMap;
		//爆头记录表
		TMap<ABlasterCharacter*, uint32> HeadShotHitMap;
		
		for (auto HitTarget : HitTargets)
		{
			FHitResult FireHit;
			WeaponTraceHit(Start, HitTarget, FireHit);

			ABlasterCharacter* BlasterCharacterx = Cast<ABlasterCharacter>(FireHit.GetActor());
			if (BlasterCharacterx)
			{
				const bool bHeadShot = FireHit.BoneName.ToString() == FString("head");
				if (bHeadShot)
				{
					if (HeadShotHitMap.Contains(BlasterCharacterx))HeadShotHitMap[BlasterCharacterx]++;
					else HeadShotHitMap.Emplace(BlasterCharacterx, 1);
				}
				else
				{
					if (HitMap.Contains(BlasterCharacterx))HitMap[BlasterCharacterx]++;
					else HitMap.Emplace(BlasterCharacterx, 1);
				}
				
				


			}
			if (ImpactNiagara)
			{
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ImpactNiagara, FireHit.ImpactPoint, FireHit.ImpactNormal.Rotation());
			}

		}
		TArray<ABlasterCharacter*> HitCharacters;
		//将被命中的角色伤害加到总伤害中
		TMap<ABlasterCharacter*, float> DamageMap;
		//计算身体--》DamageMap
		for (auto HitPair : HitMap)
		{
			
			if (HitPair.Key  && InstigatorController)
			{
				DamageMap.Emplace(HitPair.Key, HitPair.Value * Damage);
				HitCharacters.AddUnique(HitPair.Key);
			}
			
		}
		//计算爆头--》DamageMap
		for (auto HeadShotHitPair : HeadShotHitMap)
		{

			if (HeadShotHitPair.Key)
			{
				if (DamageMap.Contains(HeadShotHitPair.Key))DamageMap[HeadShotHitPair.Key]+= HeadShotHitPair.Value*HeadShotDamage;
				else DamageMap.Emplace(HeadShotHitPair.Key, HeadShotHitPair.Value * HeadShotDamage);
				HitCharacters.AddUnique(HeadShotHitPair.Key);
			}

		}
		//应用伤害
		for (auto DamagePair : DamageMap)
		{
			if (DamagePair.Key&& InstigatorController)
			{
				bool bCauseAuthDamage = !bUseServerSideRewind || OwnerPawn->IsLocallyControlled();
				if (HasAuthority() && bCauseAuthDamage)
				{
					UGameplayStatics::ApplyDamage(
						DamagePair.Key,//被击中角色
						DamagePair.Value,//伤害已经计算好了
						InstigatorController,
						this,
						UDamageType::StaticClass()
					);
				}
			}
		}
		
		if (!HasAuthority() && bUseServerSideRewind)
		{
			BlasterCharacter = BlasterCharacter == nullptr ? Cast<ABlasterCharacter>(OwnerPawn) : BlasterCharacter;
			BlasterPlayerContoller = BlasterPlayerContoller == nullptr ? Cast<ABlasterPlayerController>(InstigatorController) : BlasterPlayerContoller;
			if (BlasterCharacter && BlasterCharacter->IsLocallyControlled() && BlasterPlayerContoller && BlasterCharacter->GetLagCompensation())
			{
				BlasterCharacter->GetLagCompensation()->ShotgunServerScoreReques(
					HitCharacters,
					Start,
					HitTargets,
					BlasterPlayerContoller->GetServerTime() - BlasterPlayerContoller->SingleTripTime,
					this
				);
			}
		}
	}



}

void AShotgun::ShotgunTraceEndWithScatter(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets)
{
	UE_LOG(LogTemp, Display, TEXT("ShotgunTraceEndWithScatter"));
	const USkeletalMeshSocket* MzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if (!MzzleFlashSocket)return;
	const FTransform SocketTransform = MzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector TraceStart = SocketTransform.GetLocation();
	const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
	const FVector SphereCenter = TraceStart + ToTargetNormalized * DistanceToSphere;

	
	for (uint32 i = 0;i<NumberOfPellets;i++)
	{
		const FVector RandVec = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
		const FVector EndLoc = SphereCenter + RandVec;
		FVector ToEndLoc = EndLoc - TraceStart;
		ToEndLoc = TraceStart + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size();
		HitTargets.Add(ToEndLoc);
	}

}
