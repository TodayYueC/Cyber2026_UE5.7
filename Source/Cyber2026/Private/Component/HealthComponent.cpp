// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "Component/HealthComponent.h"

UHealthComponent::UHealthComponent()
	: CurrentHealth(MaxHealth)
{
	// 生命值组件不需要每帧更新
	PrimaryComponentTick.bCanEverTick = false;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	// 游戏开始时设置当前血量为最大血量
	CurrentHealth = MaxHealth;
}

void UHealthComponent::SetCurrentHealth(float NewHealth)
{
	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(NewHealth, 0.0f, MaxHealth);

	// 仅在值改变时广播
	if (!FMath::IsNearlyEqual(OldHealth, CurrentHealth))
	{
		OnHealthChanged.Broadcast(CurrentHealth);
	}
}

float UHealthComponent::TakeDamage(float DamageAmount)
{
	if (DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Max(CurrentHealth - DamageAmount, 0.0f);
	
	const float ActualDamage = OldHealth - CurrentHealth;
	
	if (ActualDamage > 0.0f)
	{
		OnHealthChanged.Broadcast(CurrentHealth);
	}
	
	return ActualDamage;
}

float UHealthComponent::Heal(float HealAmount)
{
	if (HealAmount <= 0.0f || CurrentHealth >= MaxHealth)
	{
		return 0.0f;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Min(CurrentHealth + HealAmount, MaxHealth);
	
	const float ActualHeal = CurrentHealth - OldHealth;
	
	if (ActualHeal > 0.0f)
	{
		OnHealthChanged.Broadcast(CurrentHealth);
	}
	
	return ActualHeal;
}

