// Fill out your copyright notice in the Description page of Project Settings.


#include "BlockEnemyTeamPlayer.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Blaster/Blaster.h"

// Sets default values
ABlockEnemyTeamPlayer::ABlockEnemyTeamPlayer()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	BoxComp = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComp"));
	SetRootComponent(BoxComp);   // 明确设为根组件

	BoxComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);   // 角色移动靠查询，不需要物理
	BoxComp->SetCollisionObjectType(ECC_WorldStatic);
	BoxComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	BoxComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);   // 挡住所有角色

}

// Called when the game starts or when spawned
void ABlockEnemyTeamPlayer::BeginPlay()
{
	Super::BeginPlay();
	
}







