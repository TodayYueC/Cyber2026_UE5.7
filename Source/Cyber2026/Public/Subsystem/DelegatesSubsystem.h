// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DelegatesSubsystem.generated.h"

// ==================== 委托声明 ====================

/** 生命值变化委托 - 参数为生命值百分比 (0.0 - 1.0) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthPercentChanged, float, HealthPercent);

/** 体力值变化委托 - 参数为体力百分比 (0.0 - 1.0) */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSPPercentChanged, float, SPPercent);

/** 面具状态变化委托 - 参数为是否激活红色面具 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMaskStateChanged, bool, bIsRedMaskActive);

/** 开火闪光委托 - 无参数，用于触发UI闪光效果 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFireFlash);

/**
 * UDelegatesSubsystem - 全局事件广播子系统
 * 
 * 作为GameInstance的子系统，提供全局事件广播功能。
 * 用于解耦UI与游戏逻辑之间的通信。
 * 
 * 设计目的：
 * - 允许UI订阅游戏状态变化而不直接依赖游戏对象
 * - 提供统一的事件分发机制
 * - 简化跨系统通信
 * 
 * 使用示例：
 * @code
 * if (UDelegatesSubsystem* DS = GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
 * {
 *     DS->OnHealthPercentChanged.Broadcast(0.75f);
 * }
 * @endcode
 */
UCLASS()
class CYBER2026_API UDelegatesSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// ==================== 事件委托 ====================
	
	/** 当玩家生命值百分比变化时广播 */
	UPROPERTY(BlueprintAssignable, Category = "Events|Health")
	FOnHealthPercentChanged OnHealthPercentChanged;

	/** 当玩家生命值百分比变化时广播（兼容旧名称） */
	UPROPERTY(BlueprintAssignable, Category = "Events|Health")
	FOnHealthPercentChanged CurrentHealthDelegate;

	/** 当玩家体力值百分比变化时广播 */
	UPROPERTY(BlueprintAssignable, Category = "Events|Stamina")
	FOnSPPercentChanged OnSPPercentChanged;

	/** 当玩家体力值百分比变化时广播（兼容旧名称） */
	UPROPERTY(BlueprintAssignable, Category = "Events|Stamina")
	FOnSPPercentChanged CurrentSPDelegate;

	/** 当玩家面具状态变化时广播 */
	UPROPERTY(BlueprintAssignable, Category = "Events|Mask")
	FOnMaskStateChanged OnMaskStateChanged;

	/** 当玩家面具状态变化时广播（兼容旧名称） */
	UPROPERTY(BlueprintAssignable, Category = "Events|Mask")
	FOnMaskStateChanged VisibleChangeDelegate;

	/** 当玩家开火时广播，用于触发UI闪光效果 */
	UPROPERTY(BlueprintAssignable, Category = "Events|Combat")
	FOnFireFlash OnFireFlashDelegate;
};
