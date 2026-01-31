// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/FightHud.h"
#include "Components/ProgressBar.h"
#include "Subsystem/DelegatesSubsystem.h"

void UFightHud::NativeConstruct()
{
	Super::NativeConstruct();
	
	if (UDelegatesSubsystem* DelegatesSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
	{
		DelegatesSubsystem->CurrentHealthDelegate.AddDynamic(this, &UFightHud::UpdateHealthBar);
		DelegatesSubsystem->CurrentSPDelegate.AddDynamic(this, &UFightHud::UpdateSPBar);
	}
}

void UFightHud::UpdateHealthBar(float HealthPercent)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(HealthPercent);
	}
}

void UFightHud::UpdateSPBar(float SPPercent)
{
	if (SPBar)
	{
		SPBar->SetPercent(SPPercent);
	}
}
