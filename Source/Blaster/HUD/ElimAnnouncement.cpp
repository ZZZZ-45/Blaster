// Fill out your copyright notice in the Description page of Project Settings.


#include "ElimAnnouncement.h"

void UElimAnnouncement::SetEElimAnnouncementText(FString AttacherName, FString VictimName)
{
	FString ElimAnnouncementText = FString::Printf(TEXT("%s Elimmed %s"), *AttacherName, *VictimName);
	if (AnnouncementText)
	{
		AnnouncementText->SetText(FText::FromString(ElimAnnouncementText));
	}
}
