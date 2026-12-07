// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "CharacterOverlap.generated.h"

/**
 * 
 */
UCLASS()
class BLASTER_API UCharacterOverlap : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UPROPERTY(meta=(BindWidget))
	UProgressBar* HealthBar;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* HealthText;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* ShieldBar;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* ShieldText;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* ScoreAmount;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* DefeatsAmount;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* WeaponAmmoAmount;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* CarriedAmmoAmount;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* MatchCountdownText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* GrenadesText;
	UPROPERTY(meta = (BindWidget))
	UImage* HighPingImage;
	UPROPERTY(meta = (BindWidgetAnim),Transient)
	UWidgetAnimation* HightPingAnimation;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* BlueTeamScoreText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* RedTeamScoreText;
	UPROPERTY(meta = (BindWidget))
	UTextBlock* DivideText;

};
