// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

/** 当生命值变化时广播的委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChangedDelegate, float, CurrentHealth);

/**
 * UHealthComponent - 生命值管理组件
 * 
 * 为Actor提供生命值管理功能，包括伤害处理和生命值变化事件广播。
 * 
 * 使用方法：
 * 1. 添加到需要生命值的Actor上
 * 2. 设置MaxHealth
 * 3. 订阅OnHealthChanged事件以响应生命值变化
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CYBER2026_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHealthComponent();

	/** 生命值变化时广播的事件 */
	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnHealthChangedDelegate OnHealthChanged;

	// ==================== 生命值访问接口 ====================
	
	/** 获取当前生命值 */
	UFUNCTION(BlueprintPure, Category = "Health")
	FORCEINLINE float GetCurrentHealth() const { return CurrentHealth; }

	/** 获取最大生命值 */
	UFUNCTION(BlueprintPure, Category = "Health")
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }

	/** 获取生命值百分比 (0.0 - 1.0) */
	UFUNCTION(BlueprintPure, Category = "Health")
	FORCEINLINE float GetHealthPercent() const 
	{ 
		return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f; 
	}

	/** 检查是否存活 */
	UFUNCTION(BlueprintPure, Category = "Health")
	FORCEINLINE bool IsAlive() const { return CurrentHealth > 0.0f; }

	// ==================== 生命值修改接口 ====================
	
	/** 设置当前生命值（会被限制在0到MaxHealth之间） */
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetCurrentHealth(float NewHealth);

	/** 
	 * 对组件造成伤害
	 * @param DamageAmount 伤害值
	 * @return 实际造成的伤害值
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float TakeDamage(float DamageAmount);

	/** 
	 * 恢复生命值
	 * @param HealAmount 治疗量
	 * @return 实际恢复的生命值
	 */
	UFUNCTION(BlueprintCallable, Category = "Health")
	float Heal(float HealAmount);

protected:
	virtual void BeginPlay() override;

	/** 最大生命值 */
	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

private:
	/** 当前生命值 */
	float CurrentHealth;
};
