// Fill out your copyright notice in the Description page of Project Settings.


#include "ReturnToMainMenu.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "Blaster/PlayerController/BlasterPlayerController.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Blaster/GameMode/LobbyGameMode.h"
#include "MultiplayerSessionsSubsystem.h"


void UReturnToMainMenu::NativeConstruct()
{
	Super::NativeConstruct();
	// 在这里绑定按钮事件
	if (ReturnButton&& !ReturnButton->OnClicked.IsBound())
	{
		ReturnButton->OnClicked.AddDynamic(this, &UReturnToMainMenu::ReturnButtonClicked);
	}
	if (ContinueButton && !ContinueButton->OnClicked.IsBound())
	{
		ContinueButton->OnClicked.AddDynamic(this, &UReturnToMainMenu::ContinueButtonClicked);
	}
	
}

//q或ESC绑定的动作调用这个函数，显示返回主菜单的UI
//赋值MultiplayerSessionsSubsystem
// 并MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &UReturnToMainMenu::OnDestroySession);
void UReturnToMainMenu::MenuSetup()
{
	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	bIsFocusable = true;

	UWorld* World = GetWorld();
	if (World)
	{
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if (PlayerController)
		{
			FInputModeGameAndUI InputModeData;
			InputModeData.SetWidgetToFocus(TakeWidget());
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(true);
		}

	}
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance)
	{
		MultiplayerSessionsSubsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
		if (MultiplayerSessionsSubsystem)
		{
			MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &UReturnToMainMenu::OnDestroySession);
		}
	}
	

}

//销毁会话完成时触发
//返回主菜单即返回游戏默认地图
//也可以让指定的客户端玩家“优雅地”断开连接并返回主菜单
void UReturnToMainMenu::OnDestroySession(bool bWasSuccessful)
{
	if (!bWasSuccessful)
	{
		ReturnButton->SetIsEnabled(true);
		return;
	}
	UWorld* World = GetWorld();
	if (World)
	{
		AGameModeBase* GameModeBase=World->GetAuthGameMode<AGameModeBase>();
		if (GameModeBase)
		{
			//返回主菜单即返回游戏默认地图
			GameModeBase->ReturnToMainMenuHost();
		}
		else
		{
			PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
			if (PlayerController)
			{
				//让指定的客户端玩家“优雅地”断开连接并返回主菜单
				PlayerController->ClientReturnToMainMenuWithTextReason(FText());
			}
		}
	}
}

//q或ESC绑定的动作调用这个函数
void UReturnToMainMenu::MenuTearDown()
{
	RemoveFromParent();
	UWorld* World = GetWorld();
	if (World)
	{
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if (PlayerController)
		{
			FInputModeGameOnly InputModeData;
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(false);
		}

	}
	if (ReturnButton && ReturnButton->OnClicked.IsBound())
	{
		ReturnButton->OnClicked.RemoveDynamic(this, &UReturnToMainMenu::ReturnButtonClicked);
	}
	if (MultiplayerSessionsSubsystem && MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.IsBound())
	{
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.RemoveDynamic(this, &UReturnToMainMenu::OnDestroySession);
	}
	if (ContinueButton && ContinueButton->OnClicked.IsBound())
	{
		ContinueButton->OnClicked.RemoveDynamic(this, &UReturnToMainMenu::ContinueButtonClicked);
	}
}

//使用了BlasterCharacter->OnLeftGame.AddDynamic(this, &UReturnToMainMenu::OnPlayerLeftGame);
//也会会间接使用OnLeftGame绑定的函数
void UReturnToMainMenu::ReturnButtonClicked()
{
	ReturnButton->SetIsEnabled(false);
	UWorld* World = GetWorld();
	if (World)
	{
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if (PlayerController)
		{
			ABlasterCharacter* BlasterCharacter=Cast<ABlasterCharacter>(PlayerController->GetPawn());
			if (BlasterCharacter)
			{
				BlasterCharacter->OnLeftGame.AddDynamic(this, &UReturnToMainMenu::OnPlayerLeftGame);
				BlasterCharacter->ServerLeaveGame();
			}
			else
			{
				ReturnButton->SetIsEnabled(true);
			}
		}
	}

}

void UReturnToMainMenu::ContinueButtonClicked()
{
	MenuTearDown();
	ABlasterPlayerController* BlasterPlayerController = Cast<ABlasterPlayerController>(PlayerController);
	if (BlasterPlayerController)BlasterPlayerController->SetReturnToMainMenuOpen(false);
}

//调用了MultiplayerSessionsSubsystem->DestroySession();只是普通的销毁会话
void UReturnToMainMenu::OnPlayerLeftGame()
{
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->DestroySession();
	}

}

