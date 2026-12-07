// Fill out your copyright notice in the Description page of Project Settings.


#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "MultiplayerSessionsSubsystem.h"

#include "Menu.generated.h"

/**
 * 
 */
UCLASS()
class MULTIPLAYERSESSIONS_API UMenu : public UUserWidget
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void MenuSetup(int32 InNumPublicConnections=4, FString InMatchType=FString(TEXT("FreeForAll")),FString LobbyPath=FString(TEXT("/Game/Maps/Lobby")));
	
	//显示调试信息的文本框
	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* DebugText;
	void ShowDebug(const FString& Msg);


protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	//
	//用于自定义委托的回调函数在多人会话子系统中，我们将绑定到这些回调函数
	//
	UFUNCTION()
	void OnCreateSession(bool bWasSuccessful);
	//不是动态的委托，所以不需要UFUNCTION()宏
	void OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful);
	//不是动态的委托，所以不需要UFUNCTION()宏
	void OnJoinSession(EOnJoinSessionCompleteResult::Type Result);
	UFUNCTION()
	void OnDestroySession(bool bWasSuccessful);
	UFUNCTION()
	void OnStartSession(bool bWasSuccessful);
	//---------------------------

private:
	UPROPERTY(meta = (BindWidget))
	UButton* HostButton;
	UFUNCTION()
	void HostButtonClicked();

	UPROPERTY(meta = (BindWidget))
	UButton* JoinButton;
	UFUNCTION()
	void JoinButtonClicked();

	UPROPERTY(meta = (BindWidget))
	UButton* ReconnectButton;
	UFUNCTION()
	void ReconnectButtonClicked();

	void MenuTearDown();

	
	UMultiplayerSessionsSubsystem* MultiplayerSessionsSubsystem;
	
	
	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = true))
	int32 NumPublicConnections=4;
	
	UPROPERTY(BlueprintReadWrite,meta=(AllowPrivateAccess=true))
	FString MatchType=TEXT("FreeForAll");
	
	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = true))
	FString PathToLobby=TEXT("/Game/Maps/Lobby");

};
