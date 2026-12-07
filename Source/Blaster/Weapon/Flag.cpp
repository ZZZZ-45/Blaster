// Fill out your copyright notice in the Description page of Project Settings.


#include "Flag.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Blaster/Character/BlasterCharacter.h"


AFlag::AFlag()
{
	FlagMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlagMesh"));
	SetRootComponent(FlagMesh);
	GetAreaSphere()->SetupAttachment(FlagMesh);
	GetPickupWidget()->SetupAttachment(FlagMesh);
	FlagMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	FlagMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetAreaSphere()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

}


void AFlag::BeginPlay()
{
	Super::BeginPlay();
	InitialTransform = GetActorTransform();
	
}


//在ABlasterCharacter::DropOrDestroyWeapon(AWeapon* Weapon)中被调用
//与父类相比基本没变
void AFlag::Dropped()
{
	SetWeaponState(EWeaponState::EWS_Dropped);
	//“分离规则”对象，用于告诉引擎在分离时如何处理变换和通知。
	FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
	//这行代码执行实际的分离动作。
	FlagMesh->DetachFromComponent(DetachRules);
	SetOwner(nullptr);
	BlasterCharacter = nullptr;
	BlasterPlayerContoller = nullptr;
}

void AFlag::ResetFlag()
{
	ABlasterCharacter* FlagBlasterCharacter = Cast<ABlasterCharacter>(this->GetOwner());
	if (FlagBlasterCharacter)
	{
		FlagBlasterCharacter->SetHoldingTheFlag(false);
		FlagBlasterCharacter->SetOverlappingWeapon(nullptr);
		FlagBlasterCharacter->UnCrouch();
	}
	if (!HasAuthority())return;
	FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
	FlagMesh->DetachFromComponent(DetachRules);
	SetWeaponState(EWeaponState::EWS_Initial);
	GetAreaSphere()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetAreaSphere()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);

	SetOwner(nullptr);
	BlasterCharacter = nullptr;
	BlasterPlayerContoller = nullptr;
	SetActorTransform(InitialTransform);
	
}

void AFlag::OnEquipped()
{
	ShowPickupWidget(false);
	GetAreaSphere()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FlagMesh->SetSimulatePhysics(false);
	FlagMesh->SetEnableGravity(false);
	FlagMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	FlagMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldDynamic, ECollisionResponse::ECR_Overlap);
	EnableCustomDepth(false);

}
//前边没变，在AWeapon::OnWeaponStateSet()中被调用
void AFlag::OnDropped()
{
	if (HasAuthority())
	{
		GetAreaSphere()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	FlagMesh->SetSimulatePhysics(true);
	FlagMesh->SetEnableGravity(true);
	FlagMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	FlagMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	//忽略玩家碰撞
	FlagMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	FlagMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	FlagMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_TAN);
	FlagMesh->MarkRenderStateDirty();
	EnableCustomDepth(true);
}


//让同队队友无法捡起旗帜
void AFlag::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ABlasterCharacter* BlasterCharacterCCC = Cast<ABlasterCharacter>(OtherActor);
	if (!BlasterCharacterCCC)return;
	if (BlasterCharacterCCC && BlasterCharacterCCC->GetTeam() == GetTeam())
	{
		return;
	}
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

}

void AFlag::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	Super::OnSphereEndOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex);
}

