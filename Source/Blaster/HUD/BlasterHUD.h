// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CharacterOverlap.h"
#include "Announcement.h"
#include "BlasterHUD.generated.h"

USTRUCT(BlueprintType)
struct FHUDPackafe
{
	GENERATED_BODY()
	class UTexture2D* CrosshairsCenter;
	UTexture2D* CrosshairsLeft;
	UTexture2D* CrosshairsRight;
	UTexture2D* CrosshairsTop;
	UTexture2D* CrosshairsBottom;
	float CrosshairSpread;
	FLinearColor CrosshhairsColor;

};
/**
 * 
 */
UCLASS()
class BLASTER_API ABlasterHUD : public AHUD
{
	GENERATED_BODY()

public:
	//每帧调用
	virtual void DrawHUD() override;
	UPROPERTY(EditAnywhere,Category="Player Stats")
	TSubclassOf<UCharacterOverlap> CharacterOverlapClass;
	UPROPERTY()
	UCharacterOverlap* CharacterOverlap;
	UPROPERTY(EditAnywhere, Category = "Announcement")
	TSubclassOf<UAnnouncement> AnnouncementClass;
	UPROPERTY()
	UAnnouncement* Announcement;
	void AddCharacterOverlay();
	void AddAnnouncement();
	UPROPERTY(EditAnywhere, Category = "Player Stats")
	TSubclassOf<class UElimAnnouncement> ElimAnnouncementClass;
	UPROPERTY()
	UElimAnnouncement* ElimAnnouncement;
	void AddElimAnnouncement(FString AttacherName, FString VictimName);
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;   // 新增


private:
	UPROPERTY()
	class ABlasterPlayerController* OwningPlayer;


	FHUDPackafe HUDPackafe;

	void DrawCrosshair(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor CrosshhairsColor);

	UPROPERTY(EditAnywhere)
	float CrosshairSpreadMax = 16.0f;
	//淘汰公告显示时间
	UPROPERTY(EditAnywhere)
	float ElimAnnouncementTime = 3.f;
	UPROPERTY()
	TArray<UElimAnnouncement*> ElimMessages;

	UFUNCTION()
	void ElimAnnouncementTimerFinished(UElimAnnouncement* MsgToRemove);
public:
	FORCEINLINE void SetHUDPackafe(const FHUDPackafe& Package) { HUDPackafe = Package; }
	

};
