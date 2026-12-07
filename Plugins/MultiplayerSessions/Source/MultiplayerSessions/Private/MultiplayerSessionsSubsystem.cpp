// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiplayerSessionsSubsystem.h"
#include "Online/OnlineSessionNames.h"
#include "Engine/Engine.h"
#include "Menu.h"

//获取会话接口
UMultiplayerSessionsSubsystem::UMultiplayerSessionsSubsystem()://初始化委托并绑定回调函数
	CreateSessionCompleteDelegate(FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnCreateSessionCompelte)),
	FindSessionsCompleteDelegate(FOnFindSessionsCompleteDelegate::CreateUObject(this, &ThisClass::OnFindSessionsComplete)),
	JoinSessionCompleteDelegate(FOnJoinSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnJoinSessionComplete)),
	DestroySessionCompleteDelegate(FOnDestroySessionCompleteDelegate::CreateUObject(this, &ThisClass::OnDestroySessionComplete)),
	StartSessionCompleteDelegate(FOnStartSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnStartSessionComplete))
{
	//获取会话接口
	IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
	if(OnlineSubsystem)
	{
		SessionInterface = OnlineSubsystem->GetSessionInterface();
	}
}

//只是创建一个会话，没实现别的功能除了创建会话失败时会广播
void UMultiplayerSessionsSubsystem::CreateSession(int32 NumPublicConnections, FString MatchType)
{
	DesiredNumPublicConnections = NumPublicConnections;
	DesiredMatchType = MatchType;
	if (!SessionInterface)return;
	//如果已经存在一个会话，我们需要先销毁它
	auto ExistingSession = SessionInterface->GetNamedSession(NAME_GameSession);
	if (ExistingSession)
	{
		if (Menu)
		{
			Menu->ShowDebug("Existing session found. Destroying...");
		}
		bCreateSessionOnDestroy = true;
		LastNumPublicConnections= NumPublicConnections;
		LastMatchType= MatchType;
		DestroySession();	
		return;
	}
	//将我们的委托添加到在线会话界面委托列表中
	CreateSessionCompleteDelegateHandle=SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegate);
	LastSessionSettings = MakeShareable(new FOnlineSessionSettings());
	LastSessionSettings->NumPublicConnections = NumPublicConnections;//设置公开连接数，即该会话对外宣称可加入的最大玩家数量
	LastSessionSettings->bShouldAdvertise = true;//设置为 true 表示该会话在在线服务上公开广播，其他玩家可以通过搜索发现它。
	LastSessionSettings->bIsLANMatch = IOnlineSubsystem::Get()->GetSubsystemName() == "NULL" ? true : false;//根据当前在线子系统的名称动态决定是否为局域网匹配
	LastSessionSettings->bUsesPresence = true;//开启状态展示好友可以看到你正在某个会话中，并可能通过状态直接加入
	LastSessionSettings->bAllowInvites = true;//允许发送邀请。玩家可以从该会话内向好友发送平台邀请
	LastSessionSettings->bAllowJoinViaPresence = true;//允许通过在线状态加入。结合 bUsesPresence 使用
	LastSessionSettings->bAllowJoinInProgress = true;//允许中途加入。
	LastSessionSettings->BuildUniqueId =GetBuildUniqueId();//设置构建版本标识。用于在搜索时过滤掉不同构建版本的会话，防止不兼容的客户端互相看到对方。
	LastSessionSettings->bUseLobbiesIfAvailable = true;//优先使用平台大厅（Lobby）
	//向在线会话的自定义设置中，添加一个键值对，用来标记该会话的“匹配类型”，并允许其他玩家在搜索会话时看到这个信息。
	LastSessionSettings->Set(FName(TEXT("MatchType")), MatchType, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	//获得本地玩家（即你）
	const ULocalPlayer* LocalPlayer = GetWorld() ? GetWorld()->GetFirstLocalPlayerFromController() : nullptr;
	// 1. 先判断 LocalPlayer 是否有效//---------------------------
	if (!LocalPlayer)
	{
		if (Menu)
		{
			Menu->ShowDebug("Create session LocalPlayer==nullptr.");
		}
		MultiplayerOnCreateSessionComplete.Broadcast(false);
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
		return;
	}

	// 2. 提取 NetId 并检查有效性
	TSharedPtr<const FUniqueNetId> UserId = LocalPlayer->GetPreferredUniqueNetId().GetUniqueNetId();

	if (!UserId.IsValid())
	{
		if (Menu)
		{
			Menu->ShowDebug("Create session UserId==nullptr.");
		}
		// 如果 ID 无效，直接返回失败，防止游戏崩溃或无响应
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
		MultiplayerOnCreateSessionComplete.Broadcast(false);
		return;
	}

	// 3. 传入安全的 UserId
	if (!SessionInterface->CreateSession(*UserId, NAME_GameSession, *LastSessionSettings))//-----------------------
	{
		if (Menu)
		{
			Menu->ShowDebug("CreateSession failed.");
		}
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);

		//
		//广播我们的自定义委托，以便菜单类可以使用它
		//
		MultiplayerOnCreateSessionComplete.Broadcast(false);
	}

}



//广播会话是否创建成功
void UMultiplayerSessionsSubsystem::OnCreateSessionCompelte(FName SessionName, bool bWasSuccessful)
{
	if (!SessionInterface)return;
	if (Menu && bWasSuccessful)
	{
		Menu->ShowDebug("CreateSession Success!.");
	}
	else
	{
		Menu->ShowDebug("CreateSession Failed!.");
	}
	SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);
	MultiplayerOnCreateSessionComplete.Broadcast(bWasSuccessful);
}

//只是搜索会话，没实现别的功能除了搜索会话失败时会广播
void UMultiplayerSessionsSubsystem::FindSessions(int32 MaxSearchResults)
{
	if (!SessionInterface)return;
	//如果已经存在一个会话，我们需要先销毁它
	auto ExistingSession = SessionInterface->GetNamedSession(NAME_GameSession);
	if (ExistingSession)
	{
		if (Menu)
		{
			Menu->ShowDebug("FindSessions Existing session Destroying...");
		}
		bFindSessionsOnDestroy = true;
		LastMaxSearchResults = MaxSearchResults;
		DestroySession();
		return;
	}
	FindSessionsCompleteDelegateHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegate);

	const ULocalPlayer* LocalPlayer = GetWorld() ? GetWorld()->GetFirstLocalPlayerFromController() : nullptr;

	// 1. 检查 LocalPlayer 是否有效
	if (!LocalPlayer)
	{
		if (Menu)
		{
			Menu->ShowDebug("FindSessions LocalPlayer==nullptr.");
		}
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
		MultiplayerOnFindSessionsComplete.Broadcast(TArray<FOnlineSessionSearchResult>(), false);
		return;
	}

	// 2. 提取 NetId 并检查是否为空
	TSharedPtr<const FUniqueNetId> UserId = LocalPlayer->GetPreferredUniqueNetId().GetUniqueNetId();
	if (!UserId.IsValid())
	{
		if (Menu)
		{
			Menu->ShowDebug("FindSessions UserId==nullptr.");
		}
		// ID 无效（说明 Steam 没登录好或处于 NULL 子系统），直接取消并返回
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
		MultiplayerOnFindSessionsComplete.Broadcast(TArray<FOnlineSessionSearchResult>(), false);
		return;
	}
	LastSessionSearch = MakeShareable(new FOnlineSessionSearch());
	LastSessionSearch->MaxSearchResults = MaxSearchResults;//限制在线匹配服务最多返回多少个搜索结果
	LastSessionSearch->bIsLanQuery = IOnlineSubsystem::Get()->GetSubsystemName() == "NULL" ? true : false;//决定这次搜索是否仅限局域网。当使用 "NULL" 子系统（编辑器或未配置在线服务）时设为 true
	LastSessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);//设置过滤条件：只搜索基于 Lobby 的会话
	LastSessionSearch->QuerySettings.Set(FName(TEXT("MatchType")), DesiredMatchType, EOnlineComparisonOp::Equals);//设置自定义过滤条件：只返回 MatchType 等于 DesiredMatchType 的会话
	
	
	// 3. 传入安全的 UserId 进行搜索
	if (LastSessionSearch&&!SessionInterface->FindSessions(*UserId, LastSessionSearch.ToSharedRef()))
	{
		if (Menu)
		{
			Menu->ShowDebug("FindSessions Failed.");
		}
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
		MultiplayerOnFindSessionsComplete.Broadcast(TArray<FOnlineSessionSearchResult>(), false);
	}
	
}

//广播搜索会话1：搜索结果和2：是否成功
void UMultiplayerSessionsSubsystem::OnFindSessionsComplete(bool bWasSuccessful)
{
	if (!SessionInterface)return;
	SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);
	//顺带给 LastSessionSearch 判空，避免空指针崩溃
	if (!LastSessionSearch.IsValid() || LastSessionSearch->SearchResults.Num() <= 0)
	{
		if (Menu)
		{
			Menu->ShowDebug("OnFindSessionsComplete FindSessions Failed!.");
		}
		MultiplayerOnFindSessionsComplete.Broadcast(TArray<FOnlineSessionSearchResult>(), false);
		return;
	}
	if (Menu&& bWasSuccessful)
	{
		Menu->ShowDebug("OnFindSessionsComplete FindSessions Success.");
	}
	MultiplayerOnFindSessionsComplete.Broadcast(LastSessionSearch->SearchResults, bWasSuccessful);
}

//只是加入一个会话，没实现别的功能除了加入会话失败时会广播
void UMultiplayerSessionsSubsystem::JoinSession(const FOnlineSessionSearchResult& SessionResult)
{
	if (!SessionInterface)
	{
		MultiplayerOnJoinSessionComplete.Broadcast(EOnJoinSessionCompleteResult::UnknownError);
		return;
	}
	
	//const ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();
	const ULocalPlayer* LocalPlayer = GetWorld() ? GetWorld()->GetFirstLocalPlayerFromController() : nullptr;
	if (!LocalPlayer)
	{
		if (Menu)
		{
			Menu->ShowDebug("JoinSession LocalPlayer==nullptr.");
		}
		MultiplayerOnJoinSessionComplete.Broadcast(EOnJoinSessionCompleteResult::UnknownError);
		return;
	}

	// 2. 提取 NetId 并检查是否为空（必须加 .GetUniqueNetId()）
	TSharedPtr<const FUniqueNetId> UserId = LocalPlayer->GetPreferredUniqueNetId().GetUniqueNetId();
	if (!UserId.IsValid())
	{
		if (Menu)
		{
			Menu->ShowDebug("JoinSession UserId==nullptr.");
		}
		MultiplayerOnJoinSessionComplete.Broadcast(EOnJoinSessionCompleteResult::UnknownError);
		return;
	}
	JoinSessionCompleteDelegateHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegate);
	// 4. 传入安全的 UserId 进行加入
	FOnlineSessionSearchResult& ModifiableResult = const_cast<FOnlineSessionSearchResult&>(SessionResult);
	ModifiableResult.Session.SessionSettings.bUsesPresence = true;
	ModifiableResult.Session.SessionSettings.bUseLobbiesIfAvailable = true;

	if (!SessionInterface->JoinSession(*UserId, NAME_GameSession, ModifiableResult))
	{
		if (Menu)
		{
			Menu->ShowDebug("JoinSession Failed.");
		}
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);
		MultiplayerOnJoinSessionComplete.Broadcast(EOnJoinSessionCompleteResult::UnknownError);
	}
	
		
}
//广播加入会话的结果并注销委托
void UMultiplayerSessionsSubsystem::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (!SessionInterface)return;
	if (Menu&& Result==EOnJoinSessionCompleteResult::Success)
	{
		Menu->ShowDebug("OnJoinSessionComplete JoinSession Success.");
	}
	else if (Menu)
	{
		Menu->ShowDebug("OnJoinSessionComplete JoinSession Failed.");
	}
	SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);
	MultiplayerOnJoinSessionComplete.Broadcast(Result);
}

//只是销毁一个会话，没实现别的功能除了销毁会话失败时会广播
void UMultiplayerSessionsSubsystem::DestroySession()
{
	if (!SessionInterface)
	{
		MultiplayerOnDestroySessionComplete.Broadcast(false);
		return;
	}
	DestroySessionCompleteDelegateHandle=SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteDelegate);
	if (!SessionInterface->DestroySession(NAME_GameSession))
	{
		if (Menu)
		{
			Menu->ShowDebug("DestroySession Failed.");
		}
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteDelegateHandle);
		MultiplayerOnDestroySessionComplete.Broadcast(false);
	}

}

void UMultiplayerSessionsSubsystem::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (!SessionInterface)return;
	SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteDelegateHandle);
	if (bWasSuccessful && bCreateSessionOnDestroy)
	{
		if (Menu)
		{
			Menu->ShowDebug("DestroySession Success.");
		}
		bCreateSessionOnDestroy = false;
		CreateSession(LastNumPublicConnections, LastMatchType);
	}
	if (bWasSuccessful && bFindSessionsOnDestroy)
	{
		if (Menu)
		{
			Menu->ShowDebug("DestroySession Old Success.");
		}
		bFindSessionsOnDestroy = false;
		FindSessions(LastMaxSearchResults);
	}
	if (!bWasSuccessful)
	{
		if (Menu)
		{
			Menu->ShowDebug("DestroySession Failed.");
		}
	}
	MultiplayerOnDestroySessionComplete.Broadcast(bWasSuccessful);

}

void UMultiplayerSessionsSubsystem::StartSession()
{
	if (!SessionInterface)return;
	// 1. 将你的回调注册到会话接口的委托列表中
	StartSessionCompleteDelegateHandle = SessionInterface->AddOnStartSessionCompleteDelegate_Handle(StartSessionCompleteDelegate);

	// 2. 发起开始会话的异步请求
	if (!SessionInterface->StartSession(NAME_GameSession))
	{
		// 如果连请求都没发出去，立刻清理委托并广播失败
		SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionCompleteDelegateHandle);
		MultiplayerOnStartSessionComplete.Broadcast(false); // 假设你有这个自定义委托
	}
}


void UMultiplayerSessionsSubsystem::OnStartSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (!SessionInterface)return;
	// 异步操作完成，务必清理掉句柄
	SessionInterface->ClearOnStartSessionCompleteDelegate_Handle(StartSessionCompleteDelegateHandle);

	// 广播结果给你的游戏逻辑（比如由 GameMode 监听，然后执行 ServerTravel）
	MultiplayerOnStartSessionComplete.Broadcast(bWasSuccessful);
}

///
bool UMultiplayerSessionsSubsystem::HasSession()
{
	auto ExistingSession = SessionInterface->GetNamedSession(NAME_GameSession);
	if (ExistingSession)
	{
		return true;
	}
	return false;
}

void UMultiplayerSessionsSubsystem::ReconnectToSession()
{
	bool bHasSession = HasSession();
	if (bHasSession)
	{
		FString ConnectString;
		// 直接用会话名解析连接地址
		if (SessionInterface->GetResolvedConnectString(NAME_GameSession, ConnectString))
		{
			// 拿到地址后，直接让 PlayerController 旅行过去
			if (APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController())
			{
				if (Menu)
				{
					Menu->ShowDebug("ReconnectToSession Get PlayerController Success.");
				}
				PC->ClientTravel(ConnectString, ETravelType::TRAVEL_Absolute);
			}
			else
			{
				DestroySession();
				if (Menu)
				{
					Menu->ShowDebug("ReconnectToSession Get PlayerController failed.");
					Menu->ShowDebug("Destroy Old Session.");
				}
			}
		}
	}
}
