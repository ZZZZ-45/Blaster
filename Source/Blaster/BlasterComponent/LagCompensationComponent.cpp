// Fill out your copyright notice in the Description page of Project Settings.


#include "LagCompensationComponent.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Blaster/Weapon/Weapon.h"
#include "Blaster/Blaster.h"

// Sets default values for this component's properties
ULagCompensationComponent::ULagCompensationComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void ULagCompensationComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	FFramePackage Package;
	SaveFramePackage(Package);
	//显示玩家命中盒子
	//ShowFramePackage(Package,FColor::Orange);
}

// Called every frame
void ULagCompensationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
	SaveFramePackage();

}
//保存帧包
void ULagCompensationComponent::SaveFramePackage()
{
	if (Character == nullptr || !Character->HasAuthority())return;
	if (FrameHistory.Num() <= 1)
	{
		FFramePackage ThisFrame;
		SaveFramePackage(ThisFrame);
		FrameHistory.AddHead(ThisFrame);
	}
	else
	{
		float HistoryLength = FrameHistory.GetHead()->GetValue().Time - FrameHistory.GetTail()->GetValue().Time;
		while (HistoryLength > MaxRecordTime)
		{
			FrameHistory.RemoveNode(FrameHistory.GetTail());
			HistoryLength = FrameHistory.GetHead()->GetValue().Time - FrameHistory.GetTail()->GetValue().Time;
		}
		FFramePackage ThisFrame;
		SaveFramePackage(ThisFrame);
		FrameHistory.AddHead(ThisFrame);
	}
}

void ULagCompensationComponent::SaveFramePackage(FFramePackage& Package)
{
	Character = Character == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : Character;
	if (Character)
	{
		Package.Time = GetWorld()->GetTimeSeconds();
		Package.Character = Character;
		for (auto& BoxPair : Character->HitCollisionBoxes)
		{
			FBoxInformation BoxInformation;
			BoxInformation.Location = BoxPair.Value->GetComponentLocation();
			BoxInformation.Rotation = BoxPair.Value->GetComponentRotation();
			BoxInformation.BoxExtent = BoxPair.Value->GetScaledBoxExtent();
			Package.HitBoxInfo.Add(BoxPair.Key, BoxInformation);
		}

	}
}
FFramePackage ULagCompensationComponent::InterpBetweenFrame(const FFramePackage& OlderFrame, const FFramePackage& YoungerFrame, float HitTime)
{
	const float Distance = YoungerFrame.Time - OlderFrame.Time;
	if (Distance <= KINDA_SMALL_NUMBER)
	{
		return YoungerFrame;
	}
	const float InterpFraction = FMath::Clamp((HitTime - OlderFrame.Time) / Distance,0.f,1.f);
	FFramePackage InterpFramePackage;
	InterpFramePackage.Time = HitTime;
	for (auto& YoungerPair : YoungerFrame.HitBoxInfo)
	{
		const FName& BoxInfoName = YoungerPair.Key;
		const FBoxInformation& OlderBox = OlderFrame.HitBoxInfo[BoxInfoName];
		const FBoxInformation& YoungerBox= YoungerFrame.HitBoxInfo[BoxInfoName];
		FBoxInformation InterpBoxInfo;
		InterpBoxInfo.Location = FMath::VInterpTo(OlderBox.Location, YoungerBox.Location, 1.f, InterpFraction);
		InterpBoxInfo.Rotation = FMath::RInterpTo(OlderBox.Rotation, YoungerBox.Rotation, 1.f, InterpFraction);
		InterpBoxInfo.BoxExtent = YoungerBox.BoxExtent;
		InterpFramePackage.HitBoxInfo.Add(BoxInfoName, InterpBoxInfo);
	}

	return InterpFramePackage;
}
FServerSideRewingResult ULagCompensationComponent::ConfirmHit(const FFramePackage& Package, ABlasterCharacter* HitCaracter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation)
{
	FServerSideRewingResult Result;
	UWorld* World = GetWorld();
	// 历史太旧时返回空包：直接拒绝，不要用当前姿势判定
	if (!World || !HitCaracter || !HitCaracter->GetMesh() || Package.HitBoxInfo.Num() == 0) return Result;

	UBoxComponent* HeadBox = HitCaracter->HitCollisionBoxes.FindRef(FName("head"));
	if (!HeadBox) return Result;

	FFramePackage CurrentFrame;
	CacheBoxPositions(HitCaracter, CurrentFrame);
	const ECollisionEnabled::Type OriginalMeshCollision = HitCaracter->GetMesh()->GetCollisionEnabled();

	MoveBoxes(HitCaracter, Package);
	EnableCharacterMeshCollision(HitCaracter, ECollisionEnabled::NoCollision);

	const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
	FHitResult Hit;

	// 第一轮：只开头部
	HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
	World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_HitBox);
	if (Hit.bBlockingHit && Hit.GetActor() == HitCaracter)
	{
		Result.bHitConfirmed = true;
		Result.bHeadShot = true;
	}
	else
	{
		// 第二轮：开启所有盒子
		for (auto& HitBoxPair : HitCaracter->HitCollisionBoxes)
		{
			if (HitBoxPair.Value)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
			}
		}
		World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_HitBox);
		Result.bHitConfirmed = Hit.bBlockingHit && Hit.GetActor() == HitCaracter;
	}

	// 只有一个出口，保证一定会恢复
	ResetHitBoxes(HitCaracter, CurrentFrame);
	EnableCharacterMeshCollision(HitCaracter, OriginalMeshCollision);
	return Result;
	
}
FServerSideRewingResult ULagCompensationComponent::ProjectileConfirmHit(const FFramePackage& Package, ABlasterCharacter* HitCaracter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime)
{
	FServerSideRewingResult Result;
	UWorld* World = GetWorld();
	// 历史太旧时返回空包：直接拒绝，不要用当前姿势判定
	if (!World || !HitCaracter || !HitCaracter->GetMesh() || Package.HitBoxInfo.Num() == 0) return Result;

	UBoxComponent* HeadBox = HitCaracter->HitCollisionBoxes.FindRef(FName("head"));
	if (!HeadBox) return Result;

	FFramePackage CurrentFrame;
	CacheBoxPositions(HitCaracter, CurrentFrame);
	const ECollisionEnabled::Type OriginalMeshCollision = HitCaracter->GetMesh()->GetCollisionEnabled();

	MoveBoxes(HitCaracter, Package);
	EnableCharacterMeshCollision(HitCaracter, ECollisionEnabled::NoCollision);

	// 弹道预测参数（两轮共用）
	FPredictProjectilePathParams PathParams;
	PathParams.OverrideGravityZ = 0.f;
	PathParams.bTraceWithChannel = true;
	PathParams.bTraceWithCollision = true;
	PathParams.TraceChannel = ECC_HitBox;
	PathParams.StartLocation = TraceStart;
	PathParams.LaunchVelocity = InitialVelocity;
	PathParams.MaxSimTime = MaxRecordTime;
	PathParams.ProjectileRadius = 5.f;
	PathParams.SimFrequency = 15.f;
	PathParams.ActorsToIgnore.Add(GetOwner());   // 忽略射击者自己

	FPredictProjectilePathResult PathResult;

	// 第一轮：只开头部
	HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
	UGameplayStatics::PredictProjectilePath(this, PathParams, PathResult);

	if (PathResult.HitResult.bBlockingHit && PathResult.HitResult.GetActor() == HitCaracter)
	{
		Result.bHitConfirmed = true;
		Result.bHeadShot = true;
	}
	else
	{
		// 第二轮：开启所有盒子
		for (auto& HitBoxPair : HitCaracter->HitCollisionBoxes)
		{
			if (HitBoxPair.Value)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
			}
		}
		UGameplayStatics::PredictProjectilePath(this, PathParams, PathResult);
		Result.bHitConfirmed = PathResult.HitResult.bBlockingHit && PathResult.HitResult.GetActor() == HitCaracter;
	}

	// 只有一个出口，保证一定会恢复
	ResetHitBoxes(HitCaracter, CurrentFrame);
	EnableCharacterMeshCollision(HitCaracter, OriginalMeshCollision);
	return Result;
}


FShotgunServerSideRewingResult ULagCompensationComponent::ShotgunConfirmHit(const TArray<FFramePackage>& FramePackages, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations)
{
	FShotgunServerSideRewingResult ShotgunResult;
	UWorld* World = GetWorld();
	if (!World) return ShotgunResult;

	// 只保留有效、不重复的帧；某个角色无效时只跳过它，不影响其他角色
	TArray<const FFramePackage*> ValidFrames;
	TSet<ABlasterCharacter*> ValidCharacters;
	for (const FFramePackage& Frame : FramePackages)
	{
		ABlasterCharacter* C = Frame.Character;
		if (!C || !C->GetMesh() || Frame.HitBoxInfo.Num() == 0 || ValidCharacters.Contains(C)) continue;
		if (!C->HitCollisionBoxes.FindRef(FName("head"))) continue;
		ValidCharacters.Add(C);
		ValidFrames.Add(&Frame);
	}
	if (ValidFrames.Num() == 0) return ShotgunResult;

	// 缓存当前状态，然后回滚
	TArray<FFramePackage> CurrentFrames;
	TArray<ECollisionEnabled::Type> OriginalMeshCollisions;
	for (const FFramePackage* Frame : ValidFrames)
	{
		FFramePackage& Current = CurrentFrames.AddDefaulted_GetRef();
		Current.Character = Frame->Character;
		CacheBoxPositions(Frame->Character, Current);
		OriginalMeshCollisions.Add(Frame->Character->GetMesh()->GetCollisionEnabled());
		MoveBoxes(Frame->Character, *Frame);
		EnableCharacterMeshCollision(Frame->Character, ECollisionEnabled::NoCollision);
	}

	TArray<bool> bPelletHitHead;
	bPelletHitHead.Init(false, HitLocations.Num());

	// 第一轮：只开头部
	for (const FFramePackage* Frame : ValidFrames)
	{
		UBoxComponent* HeadBox = Frame->Character->HitCollisionBoxes.FindRef(FName("head"));
		HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
	}
	for (int32 i = 0; i < HitLocations.Num(); ++i)
	{
		FHitResult Hit;
		const FVector TraceEnd = TraceStart + (HitLocations[i] - TraceStart) * 1.25f;
		World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_HitBox);
		ABlasterCharacter* HitChar = Cast<ABlasterCharacter>(Hit.GetActor());
		if (HitChar && ValidCharacters.Contains(HitChar))
		{
			ShotgunResult.HeadShots.FindOrAdd(HitChar)++;
			bPelletHitHead[i] = true;
		}
	}

	// 第二轮：开启身体盒子，关闭头部
	for (const FFramePackage* Frame : ValidFrames)
	{
		for (auto& HitBoxPair : Frame->Character->HitCollisionBoxes)
		{
			if (HitBoxPair.Value)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
			}
		}
		Frame->Character->HitCollisionBoxes.FindRef(FName("head"))->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	for (int32 i = 0; i < HitLocations.Num(); ++i)
	{
		if (bPelletHitHead[i]) continue;   // 已经爆头的弹丸不再计算身体命中
		FHitResult Hit;
		const FVector TraceEnd = TraceStart + (HitLocations[i] - TraceStart) * 1.25f;
		World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_HitBox);
		ABlasterCharacter* HitChar = Cast<ABlasterCharacter>(Hit.GetActor());
		if (HitChar && ValidCharacters.Contains(HitChar))
		{
			ShotgunResult.BodyShots.FindOrAdd(HitChar)++;
		}
	}

	// 恢复
	for (int32 i = 0; i < CurrentFrames.Num(); ++i)
	{
		ResetHitBoxes(CurrentFrames[i].Character, CurrentFrames[i]);
		EnableCharacterMeshCollision(CurrentFrames[i].Character, OriginalMeshCollisions[i]);
	}
	return ShotgunResult;
}

void ULagCompensationComponent::CacheBoxPositions(ABlasterCharacter* HitCaracter, FFramePackage& OutFramePackage)
{
	if (!HitCaracter)return;
	for (auto& HitBoxPair : HitCaracter->HitCollisionBoxes)
	{
		if (HitBoxPair.Value)
		{
			FBoxInformation BoxInfo;
			BoxInfo.Location = HitBoxPair.Value->GetComponentLocation();
			BoxInfo.Rotation = HitBoxPair.Value->GetComponentRotation();
			BoxInfo.BoxExtent = HitBoxPair.Value->GetScaledBoxExtent();
			OutFramePackage.HitBoxInfo.Add(HitBoxPair.Key, BoxInfo);
		}
	}
}
void ULagCompensationComponent::MoveBoxes(ABlasterCharacter* HitCaracter, const FFramePackage& Package)
{
	if (!HitCaracter)return;
	for (auto& HitBoxPair : HitCaracter->HitCollisionBoxes)
	{
		const FBoxInformation* Info = Package.HitBoxInfo.Find(HitBoxPair.Key);
		if (HitBoxPair.Value && Info)
		{
			HitBoxPair.Value->SetWorldLocationAndRotation(Info->Location, Info->Rotation);
		}
	}
}
void ULagCompensationComponent::ResetHitBoxes(ABlasterCharacter* HitCaracter, const FFramePackage& Package)
{
	if (!HitCaracter)return;
	for (auto& HitBoxPair : HitCaracter->HitCollisionBoxes)
	{
		if (!HitBoxPair.Value) continue;
		if (const FBoxInformation* Info = Package.HitBoxInfo.Find(HitBoxPair.Key))
		{
			HitBoxPair.Value->SetWorldLocationAndRotation(Info->Location, Info->Rotation);
		}
		HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		
	}
}
void ULagCompensationComponent::EnableCharacterMeshCollision(ABlasterCharacter* HitCaracter, ECollisionEnabled::Type CollisionEnabled)
{
	if (HitCaracter && HitCaracter->GetMesh())
	{
		HitCaracter->GetMesh()->SetCollisionEnabled(CollisionEnabled);
	}
}

void ULagCompensationComponent::ShowFramePackage(const FFramePackage& Package, const  FColor& Color)
{
	for (auto& BoxInfo:Package.HitBoxInfo)
	{
		DrawDebugBox(
			GetWorld(),
			BoxInfo.Value.Location,
			BoxInfo.Value.BoxExtent,
			FQuat(BoxInfo.Value.Rotation),
			Color,
			true
		);
	}

}
//在得分中被调用
FServerSideRewingResult ULagCompensationComponent::ServerSidRewind(ABlasterCharacter* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation, float HitTime)
{
	FFramePackage FrameToCheck=GetFrameToCheck(HitCharacter, HitTime);
	//确认命中
	return ConfirmHit(FrameToCheck, HitCharacter, TraceStart, HitLocation);

}

FServerSideRewingResult ULagCompensationComponent::ProjectileServerSidRewind(ABlasterCharacter* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime)
{
	FFramePackage FrameToCheck = GetFrameToCheck(HitCharacter, HitTime);
	return ProjectileConfirmHit(FrameToCheck,HitCharacter, TraceStart, InitialVelocity, HitTime);
}


FShotgunServerSideRewingResult ULagCompensationComponent::ShotgunServerSideRewind(const TArray<ABlasterCharacter*>& HitCharacters, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations, float HitTime)
{
	TArray<FFramePackage> FramesToCheck;
	for (auto& HitCharacter : HitCharacters)
	{
		FramesToCheck.Add(GetFrameToCheck(HitCharacter, HitTime));
	}

	return ShotgunConfirmHit(FramesToCheck, TraceStart, HitLocations);
}


//回滚命中盒子
FFramePackage ULagCompensationComponent::GetFrameToCheck(ABlasterCharacter* HitCharacter, float HitTime)
{
	bool bReturn = !HitCharacter ||
		!HitCharacter->GetLagCompensation() ||
		!HitCharacter->GetLagCompensation()->FrameHistory.GetHead() ||
		!HitCharacter->GetLagCompensation()->FrameHistory.GetTail();
	if (bReturn)return FFramePackage();
	//要检查验证的帧包一个击中
	FFramePackage FramePackage;
	bool bShouldInterpolate = true;
	const TDoubleLinkedList<FFramePackage>& History = HitCharacter->GetLagCompensation()->FrameHistory;
	const float OldesHistoryTime = History.GetTail()->GetValue().Time;
	const float NewesHistoryTime = History.GetHead()->GetValue().Time;
	if (OldesHistoryTime > HitTime)
	{
		//太早了，延迟太高处理服务端回滚
		return FFramePackage();
	}
	if (OldesHistoryTime == HitTime)
	{
		FramePackage = History.GetTail()->GetValue();
		bShouldInterpolate = false;
	}
	if (NewesHistoryTime <= HitTime)
	{
		FramePackage = History.GetHead()->GetValue();
		bShouldInterpolate = false;
	}
	//节点指针
	auto Younger = History.GetHead();
	auto Older = Younger;
	while (Older->GetValue().Time > HitTime)
	{
		if (Older->GetNextNode() == nullptr)break;
		Older = Older->GetNextNode();
		if (Older->GetValue().Time > HitTime)
		{
			Younger = Older;
		}
	}
	//可能性极低
	if (Older->GetValue().Time == HitTime)
	{
		FramePackage = Older->GetValue();
		bShouldInterpolate = false;
	}
	if (bShouldInterpolate)
	{
		//差值在新旧帧之间
		FramePackage = InterpBetweenFrame(Older->GetValue(), Younger->GetValue(), HitTime);
	}
	FramePackage.Character = HitCharacter;
	return FramePackage;
}


//命中武器得分
void ULagCompensationComponent::ServerScoreReques_Implementation(ABlasterCharacter* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize& HitLocation, float HitTime, AWeapon* DamageCauser)
{
	FServerSideRewingResult Confirm = ServerSidRewind(HitCharacter, TraceStart, HitLocation, HitTime);
	if (Character&&HitCharacter && DamageCauser &&Confirm.bHitConfirmed)
	{
		const float Damage = Confirm.bHeadShot ? DamageCauser->GetHeadShotDamage() : DamageCauser->GetDamage();

		UGameplayStatics::ApplyDamage(
			HitCharacter, 
			Damage,
			Character->Controller,
			DamageCauser,
			UDamageType::StaticClass()
		);
	}

}
//Projectile得分
void ULagCompensationComponent::ProjectileServerScoreReques_Implementation(ABlasterCharacter* HitCharacter, const FVector_NetQuantize& TraceStart, const FVector_NetQuantize100& InitialVelocity, float HitTime, AWeapon* DamageCauser)
{
	if (!Character || !HitCharacter || !DamageCauser) return;

	FServerSideRewingResult Confirm = ProjectileServerSidRewind(HitCharacter, TraceStart, InitialVelocity, HitTime);
	if (Confirm.bHitConfirmed)
	{
		const float Damage = Confirm.bHeadShot ? DamageCauser->GetHeadShotDamage() : DamageCauser->GetDamage();
		UGameplayStatics::ApplyDamage(HitCharacter, Damage, Character->Controller, DamageCauser, UDamageType::StaticClass());
	}
}



//霰弹枪得分
void ULagCompensationComponent::ShotgunServerScoreReques_Implementation(const TArray<ABlasterCharacter*>& HitCharacters, const FVector_NetQuantize& TraceStart, const TArray<FVector_NetQuantize>& HitLocations, float HitTime, AWeapon* DamageCauser)
{
	if (!Character || !DamageCauser) return;

	TArray<ABlasterCharacter*> UniqueCharacters;
	for (ABlasterCharacter* C : HitCharacters)
	{
		if (C) UniqueCharacters.AddUnique(C);
	}

	FShotgunServerSideRewingResult Confirm = ShotgunServerSideRewind(UniqueCharacters, TraceStart, HitLocations, HitTime);
	for (ABlasterCharacter* HitCharacter : UniqueCharacters)
	{
		float TotalDamage = 0.f;
		if (const uint32* Head = Confirm.HeadShots.Find(HitCharacter)) TotalDamage += *Head * DamageCauser->GetHeadShotDamage();
		if (const uint32* Body = Confirm.BodyShots.Find(HitCharacter)) TotalDamage += *Body * DamageCauser->GetDamage();
		if (TotalDamage > 0.f)
		{
			UGameplayStatics::ApplyDamage(HitCharacter, TotalDamage, Character->Controller, DamageCauser, UDamageType::StaticClass());
		}
	}
}
