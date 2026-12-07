// Fill out your copyright notice in the Description page of Project Settings.


#include "HitScanWeapon.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "WeaponTypes.h"
#include "Kismet/KismetMathLibrary.h"
#include "Blaster/BlasterComponent/LagCompensationComponent.h"

void AHitScanWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)return;
	AController* InstigatorController = OwnerPawn->Controller;
	const USkeletalMeshSocket* MzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	if (MzzleFlashSocket)
	{
		FTransform SocketTransform = MzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
		FVector Start = SocketTransform.GetLocation();
		FHitResult FireHit;
		WeaponTraceHit(Start,HitTarget,FireHit);
		ABlasterCharacter* BlasterCharacterx = Cast<ABlasterCharacter>(FireHit.GetActor());
		if (BlasterCharacterx  && InstigatorController)
		{
			bool bCauseAuthDamage = !bUseServerSideRewind || OwnerPawn->IsLocallyControlled();
			if (HasAuthority()&& bCauseAuthDamage)
			{
				const float DamageToCause = FireHit.BoneName.ToString() == FString("head") ? HeadShotDamage : Damage;
				
				UGameplayStatics::ApplyDamage(
					BlasterCharacterx,
					DamageToCause,
					InstigatorController,
					this,
					UDamageType::StaticClass()
				);
			}
			//开启延迟补偿
			else if(!HasAuthority() && bUseServerSideRewind)
			{
				BlasterCharacter = BlasterCharacter == nullptr ? Cast<ABlasterCharacter>(OwnerPawn) : BlasterCharacter;
				BlasterPlayerContoller = BlasterPlayerContoller == nullptr ? Cast<ABlasterPlayerController>(InstigatorController) : BlasterPlayerContoller;
				if (BlasterCharacter && BlasterCharacter->IsLocallyControlled() && BlasterPlayerContoller && BlasterCharacter->GetLagCompensation())
				{
					BlasterCharacter->GetLagCompensation()->ServerScoreReques(
						BlasterCharacterx,
						Start,
						HitTarget,
						BlasterPlayerContoller->GetServerTime() - BlasterPlayerContoller->SingleTripTime,
						this
					);
				}
			}

			
		}
		if (ImpactNiagara)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ImpactNiagara, FireHit.ImpactPoint, FireHit.ImpactNormal.Rotation());
		}
		
		
	}

}


void AHitScanWeapon::WeaponTraceHit(const FVector& TraceStart,const FVector& HitTarget,FHitResult& OutHit)
{
	UWorld* World = GetWorld();
	if (World)
	{
		FVector End = TraceStart + (HitTarget - TraceStart) * 1.25f;
		World->LineTraceSingleByChannel(
			OutHit,
			TraceStart,
			End,
			ECollisionChannel::ECC_Visibility
		);
		FVector BeamEnd = End;
		if (OutHit.bBlockingHit)
		{
			BeamEnd = OutHit.ImpactPoint;
		}
		else
		{
			OutHit.ImpactPoint = End;
		}

		if (BeamNiagara)
		{
			BeamComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, BeamNiagara, TraceStart,FRotator::ZeroRotator);
		}
		if (BeamComponent)
		{
			// 将终点设置为你想要的位置
			BeamComponent->SetVariableVec3(FName("Target"), BeamEnd);
		}
	}

}
