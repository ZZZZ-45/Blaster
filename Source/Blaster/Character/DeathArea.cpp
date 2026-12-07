// Fill out your copyright notice in the Description page of Project Settings.


#include "DeathArea.h"
#include "Components/BoxComponent.h"
#include "BlasterCharacter.h"
#include "Blaster/Weapon/Weapon.h"

// Sets default values
ADeathArea::ADeathArea()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	BoxComp = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComp"));
	// 设为仅查询，用于触发重叠，不产生物理阻挡
	BoxComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoxComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoxComp->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);


}

// Called when the game starts or when spawned
void ADeathArea::BeginPlay()
{
	Super::BeginPlay();
	BoxComp->OnComponentBeginOverlap.AddDynamic(this, &ADeathArea::OnSphereOverlap);
	
}

void ADeathArea::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if (BlasterCharacter)
	{
		BlasterCharacter->Elim(false);
	}
	AWeapon* Weapon = Cast<AWeapon>(OtherActor);
	if (Weapon)
	{
		Weapon->Destroy();
	}
}
