// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterHUD.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "CharacterOverlap.h"
#include "ElimAnnouncement.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/HorizontalBox.h"
#include "Components/CanvasPanelSlot.h"
#include "Blaster/PlayerController/BlasterPlayerController.h"

void ABlasterHUD::AddElimAnnouncement(FString AttacherName, FString VictimName)
{
	OwningPlayer = OwningPlayer == nullptr ? Cast<ABlasterPlayerController>(GetOwningPlayerController()) : OwningPlayer;
	if (OwningPlayer && ElimAnnouncementClass)
	{
		ElimAnnouncement = CreateWidget<UElimAnnouncement>(OwningPlayer,ElimAnnouncementClass);
		if (ElimAnnouncement)
		{
			ElimAnnouncement->SetEElimAnnouncementText(AttacherName, VictimName);
			ElimAnnouncement->AddToViewport();

			for (auto& Msg : ElimMessages)
			{
				if (Msg && Msg->AnnouncementBox)
				{
					UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Msg->AnnouncementBox);
					if (CanvasSlot)
					{
						FVector2D Position = CanvasSlot->GetPosition();
						FVector2D NewPosition(
							CanvasSlot->GetPosition().X,
							Position.Y - CanvasSlot->GetPosition().Y
						);
						CanvasSlot->SetPosition(NewPosition);
					}
					
				}
			}



			ElimMessages.Add(ElimAnnouncement);
			FTimerHandle ElimMsgTimer;
			FTimerDelegate ElimMsgDelegate;
			ElimMsgDelegate.BindUFunction(this, FName("ElimAnnouncementTimerFinished"), ElimAnnouncement);
			GetWorld()->GetTimerManager().SetTimer(
				ElimMsgTimer,
				ElimMsgDelegate,
				ElimAnnouncementTime,
				false);	
		}
	}
}

void ABlasterHUD::ElimAnnouncementTimerFinished(UElimAnnouncement* MsgToRemove)
{
	if (MsgToRemove)
	{
		MsgToRemove->RemoveFromParent();
	}
}


void ABlasterHUD::BeginPlay()
{
	Super::BeginPlay();
	if (ABlasterPlayerController* PC = Cast<ABlasterPlayerController>(GetOwningPlayerController()))
	{
		PC->ResetHUDCache();
	}
}

void ABlasterHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 旧 HUD 被销毁时，把它创建的控件从屏幕上移除，避免残留到新地图
	if (CharacterOverlap)
	{
		CharacterOverlap->RemoveFromParent();
		CharacterOverlap = nullptr;
	}
	if (Announcement)
	{
		Announcement->RemoveFromParent();
		Announcement = nullptr;
	}
	for (UElimAnnouncement* Msg : ElimMessages)
	{
		if (Msg) Msg->RemoveFromParent();
	}
	ElimMessages.Empty();
	ElimAnnouncement = nullptr;
	// 淘汰公告的计时器不再需要
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ABlasterHUD::AddCharacterOverlay()
{
	// 加上这个判断，如果已经有了，就绝对不要重复创建！
	if (CharacterOverlap)
	{
		CharacterOverlap->SetVisibility(ESlateVisibility::Visible);
		return;
	}
	APlayerController* PlayerController = GetOwningPlayerController();
	if (PlayerController && CharacterOverlapClass)
	{
		CharacterOverlap = CreateWidget<UCharacterOverlap>(PlayerController, CharacterOverlapClass);
		if (CharacterOverlap)
		{
			CharacterOverlap->AddToViewport();
		}
	}

}

void ABlasterHUD::AddAnnouncement()
{
	if (Announcement)   // 已经存在就只重新显示
	{
		Announcement->SetVisibility(ESlateVisibility::Visible);
		return;
	}

	APlayerController* PlayerController = GetOwningPlayerController();
	if (!PlayerController || !AnnouncementClass) return;

	Announcement = CreateWidget<UAnnouncement>(PlayerController, AnnouncementClass);
	if (Announcement)
	{
		Announcement->AddToViewport();
	}
}

void ABlasterHUD::DrawHUD()
{
	Super::DrawHUD();
	FVector2D ViewportSize;
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(ViewportSize);
		const FVector2D ViewportCenter(ViewportSize.X / 2.f, ViewportSize.Y / 2.f);
		float SpreadScaled = CrosshairSpreadMax * HUDPackafe.CrosshairSpread;
		if (HUDPackafe.CrosshairsCenter)
		{
			FVector2D Spread(0.f, 0.f);
			DrawCrosshair(HUDPackafe.CrosshairsCenter, ViewportCenter, Spread, HUDPackafe.CrosshhairsColor);
		}
		if (HUDPackafe.CrosshairsLeft)
		{
			FVector2D Spread(-SpreadScaled, 0.f);
			DrawCrosshair(HUDPackafe.CrosshairsLeft, ViewportCenter, Spread, HUDPackafe.CrosshhairsColor);

		}
		if (HUDPackafe.CrosshairsRight)
		{
			FVector2D Spread(SpreadScaled, 0.f);
			DrawCrosshair(HUDPackafe.CrosshairsRight, ViewportCenter, Spread, HUDPackafe.CrosshhairsColor);

		}
		if (HUDPackafe.CrosshairsTop)
		{
			FVector2D Spread(0.f, -SpreadScaled);
			DrawCrosshair(HUDPackafe.CrosshairsTop, ViewportCenter, Spread, HUDPackafe.CrosshhairsColor);

		}
		if (HUDPackafe.CrosshairsBottom)
		{
			FVector2D Spread(0.f, SpreadScaled);
			DrawCrosshair(HUDPackafe.CrosshairsBottom, ViewportCenter, Spread, HUDPackafe.CrosshhairsColor);

		}

	}
	

}


void ABlasterHUD::DrawCrosshair(UTexture2D* Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor CrosshhairsColor)
{
	const float TextureWidth = Texture->GetSizeX();
	const float TextureHeight= Texture->GetSizeY();
	const FVector2D TextureDrawPoint(ViewportCenter.X - TextureWidth / 2.0F+ Spread.X,
		ViewportCenter.Y - TextureHeight / 2.0F + Spread.Y );
	DrawTexture(
		Texture,
		TextureDrawPoint.X,
		TextureDrawPoint.Y,
		TextureWidth,
		TextureHeight,
		0.F,
		0.f,
		1.f,
		1.f,
		CrosshhairsColor
	);


}

