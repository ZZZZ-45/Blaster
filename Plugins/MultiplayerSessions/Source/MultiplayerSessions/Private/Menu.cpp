// Fill out your copyright notice in the Description page of Project Settings.


#include "Menu.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"
#include "Components/TextBlock.h"

void UMenu::NativeConstruct()
{

	if (HostButton)
	{
		HostButton->OnClicked.AddDynamic(this, &UMenu::HostButtonClicked);
	}
	if (JoinButton)
	{
		JoinButton->OnClicked.AddDynamic(this, &UMenu::JoinButtonClicked);
	}
	if(ReconnectButton)
	{
		ReconnectButton->OnClicked.AddDynamic(this, &UMenu::ReconnectButtonClicked);
	}

}

void UMenu::NativeDestruct()
{
	MenuTearDown();
	Super::NativeDestruct();
	
}

void UMenu::ReconnectButtonClicked()
{
	ReconnectButton->SetIsEnabled(false);
	if (DebugText)
	{
		DebugText->SetText(FText::FromString(TEXT("Reconnect Button Clicked")));
	}
	if (MultiplayerSessionsSubsystem)
	{
		ShowDebug("Reconnect to session.");
		MultiplayerSessionsSubsystem->ReconnectToSession();
	}
	else
	{
		ShowDebug("MultiplayerSessionsSubsystem is null.");
	}
}

//清理主菜单界面，并把玩家的输入控制权从 UI（鼠标点击）交还给游戏角色（键鼠控制）。
void UMenu::MenuTearDown()
{
	RemoveFromParent();
	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (PlayerController)
		{
			FInputModeGameOnly InputModeData;
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(false);
		}
	}

}


//调用了MultiplayerSessionsSubsystem->CreateSession(NumPublicConnections, MatchType);
void UMenu::HostButtonClicked()
{
	if (DebugText)
	{
		DebugText->SetText(FText::FromString(TEXT("Host Button Clicked")));
	}
	HostButton->SetIsEnabled(false);
	if (MultiplayerSessionsSubsystem)
	{
		ShowDebug("Create:" + FString::FromInt(NumPublicConnections) + " ，" + MatchType);
		MultiplayerSessionsSubsystem->CreateSession(NumPublicConnections, MatchType);
	}
	else
	{
		HostButton->SetIsEnabled(true);
	}

}

//绑定的创建会话委托函数,并ServerTravel(PathToLobby + "?listen")地图，如果失败则重新启用 HostButton
void UMenu::OnCreateSession(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		UWorld* World = GetWorld();
		if (World)
		{
			//大厅路径
			if (World->ServerTravel(PathToLobby + "?listen"))
			{
				ShowDebug("Successfully traveled to lobby.");
			}
			else
			{
				ShowDebug("Failed to travel to lobby.");
			}
		}
	}
	else
	{
		ShowDebug("Create session failed.");
		HostButton->SetIsEnabled(true);
	}

}

//调用了MultiplayerSessionsSubsystem->FindSessions(10000);
void UMenu::JoinButtonClicked()
{
	if (DebugText)
	{
		DebugText->SetText(FText::FromString(TEXT("Join Button Clicked")));
	}
	JoinButton->SetIsEnabled(false);
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->FindSessions(10000);
	}
}


//绑定的搜索会话委托函数,如果搜索成功则加入第一个匹配的会话，如果失败则重新启用 JoinButton
//调用了MultiplayerSessionsSubsystem->JoinSession(Result);
void UMenu::OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful)
{
	if (!MultiplayerSessionsSubsystem) return;
	if (!bWasSuccessful || SessionResults.Num() == 0)
	{
		ShowDebug("OnFindSessions Find Session failed.");
		if (JoinButton)
		{
			JoinButton->SetIsEnabled(true);
		}
		return;
	}

	for (const FOnlineSessionSearchResult& Result : SessionResults)  // 用 const 引用，避免拷贝
	{
		FString SettingValue;
		Result.Session.SessionSettings.Get(FName("MatchType"), SettingValue);
		if (SettingValue == MatchType)
		{
			ShowDebug("OnFindSessions Find Session Succeeded.");
			MultiplayerSessionsSubsystem->JoinSession(Result);
			return;
		}
	}
	ShowDebug("OnFindSessions Find Session failed.");
	if (JoinButton)
	{
		JoinButton->SetIsEnabled(true);
	}

}

//如果加入会话失败则重新启用 JoinButton，如果成功则获取连接字符串并执行 ClientTravel(Address, ETravelType::TRAVEL_Absolute)连接到服务器
void UMenu::OnJoinSession(EOnJoinSessionCompleteResult::Type Result)
{
	
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		ShowDebug("OnJoinSession Join Session failed.");
		if (JoinButton) JoinButton->SetIsEnabled(true);
	}
	else 
	{
		IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
		if (OnlineSubsystem)
		{
			IOnlineSessionPtr SessionInterface = OnlineSubsystem->GetSessionInterface();
			if (SessionInterface)
			{
				FString Address;
				if (SessionInterface->GetResolvedConnectString(NAME_GameSession, Address))
				{
					ShowDebug("Go to:"+Address);
					if (APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController())
					{
						PlayerController->ClientTravel(Address, ETravelType::TRAVEL_Absolute);
						return;
					}
					else
					{
						ShowDebug("OnJoinSession Get PlayerController failed.");
					}
				}
				else
				{
					ShowDebug("OnJoinSession GetResolvedConnectString failed.");
				}
				if (JoinButton) JoinButton->SetIsEnabled(true);
			}
			else
			{
				ShowDebug("OnJoinSession Get SessionInterface failed.");
			}
		}
		else
		{
			ShowDebug("OnJoinSession Get OnlineSubsystem failed.");
		}

	}
	

}

//未使用
void UMenu::OnDestroySession(bool bWasSuccessful)
{

}

void UMenu::OnStartSession(bool bWasSuccessful)
{

}
//----

//会改变NumPublicConnections = InNumPublicConnections;MatchType = InMatchType;PathToLobby = FString::Printf(TEXT("%s?listen"), *LobbyPath);
//显示UI，设置输入模式为UI模式，显示鼠标光标，绑定自定义委托
//在蓝图中调用该函数，传入参数即可设置会话的公开连接数、匹配类型和大厅路径
//并决定是否启用  ReconnectButton
void UMenu::MenuSetup(int32 InNumPublicConnections , FString InMatchType, FString LobbyPath)
{
	NumPublicConnections = InNumPublicConnections;
	MatchType = InMatchType;
	PathToLobby = FString::Printf(TEXT("%s?listen"), *LobbyPath);
	//将菜单添加到视口并设置输入模式为 UI 模式
	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	SetIsFocusable(true);
	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (PlayerController)
		{
			FInputModeUIOnly InputModeData;
			InputModeData.SetWidgetToFocus(TakeWidget());
			InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(true);
		}
	}
	//--------------------------------------------------------------------
	//用于绑定自定义委托
	MultiplayerSessionsSubsystem = GetGameInstance()->GetSubsystem<UMultiplayerSessionsSubsystem>();
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->Menu = this;
		if (MultiplayerSessionsSubsystem->HasSession())
		{
			ReconnectButton->SetIsEnabled(true);
			ShowDebug("HasSession");
		}
		else
		{
			ReconnectButton->SetIsEnabled(false);
			ReconnectButton->SetVisibility(ESlateVisibility::Hidden);
			ShowDebug("Not Have Session");
		}
		MultiplayerSessionsSubsystem->MultiplayerOnCreateSessionComplete.AddDynamic(this, &ThisClass::OnCreateSession);
		MultiplayerSessionsSubsystem->MultiplayerOnFindSessionsComplete.AddUObject(this, &ThisClass::OnFindSessions);
		MultiplayerSessionsSubsystem->MultiplayerOnJoinSessionComplete.AddUObject(this, &ThisClass::OnJoinSession);
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &ThisClass::OnDestroySession);
		MultiplayerSessionsSubsystem->MultiplayerOnStartSessionComplete.AddDynamic(this, &ThisClass::OnStartSession);
	}
	//-----------------------------------------------------------

}


// Menu.cpp
void UMenu::ShowDebug(const FString& Msg)
{
	if (DebugText)
	{
		// 1. 获取当前的文本内容（转为 FString）
		FString CurrentText = DebugText->GetText().ToString();

		// 2. 追加新文本，并加上换行符
		// 建议每次追加时在前面加 \n，这样每一行都是独立的
		FString NewText = CurrentText + TEXT("\n") + Msg;

		// 3. 设置回去
		DebugText->SetText(FText::FromString(NewText));
	}
}
