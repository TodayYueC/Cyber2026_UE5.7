// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "UI/FightHud.h"

#include "Components/ProgressBar.h"
#include "Subsystem/DelegatesSubsystem.h"

void UFightHud::NativeConstruct()
{
	Super::NativeConstruct();

	// 订阅全局事件
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->CurrentHealthDelegate.AddDynamic(this, &UFightHud::OnHealthPercentChanged);
			DS->CurrentSPDelegate.AddDynamic(this, &UFightHud::OnSPPercentChanged);
		}
	}
}

void UFightHud::NativeDestruct()
{
	// 取消订阅事件，防止悬空指针
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->CurrentHealthDelegate.RemoveDynamic(this, &UFightHud::OnHealthPercentChanged);
			DS->CurrentSPDelegate.RemoveDynamic(this, &UFightHud::OnSPPercentChanged);
		}
	}

	Super::NativeDestruct();
}

void UFightHud::OnHealthPercentChanged(float HealthPercent)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(HealthPercent);
	}
}

void UFightHud::OnSPPercentChanged(float SPPercent)
{
	if (SPBar)
	{
		SPBar->SetPercent(SPPercent);
	}
}
