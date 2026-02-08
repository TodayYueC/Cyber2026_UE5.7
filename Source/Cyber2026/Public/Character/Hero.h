// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/CharacterBase.h"
#include "Hero.generated.h"

class AWeapon;
class USpringArmComponent;
class UCameraComponent;

/**
 * AHero - 玩家控制的主角类
 * 
 * 实现节奏射击系统、体力管理、面具切换等核心玩法机制。
 * 
 * 核心系统：
 * - 节奏射击：玩家需要在节拍窗口内射击以获得伤害加成
 * - 体力系统：冲刺消耗体力，卡点射击恢复体力
 * - 面具系统：切换面具状态影响敌人可见性
 * - 连击系统：连续卡点射击获得递增的伤害倍率
 */
UCLASS()
class CYBER2026_API AHero : public ACharacterBase
{
	GENERATED_BODY()

public:
	AHero();

	//~ Begin AActor Interface
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, 
		AController* EventInstigator, AActor* DamageCauser) override;
	//~ End AActor Interface

	//~ Begin ACharacterBase Interface
	virtual void Death() override;
	//~ End ACharacterBase Interface

	// ==================== 射击系统 ====================
	
	/** 开始射击（按下开火键时调用） */
	void Fire();
	
	/** 停止射击（松开开火键时调用） */
	void StopFire();
	
	/** 切换自动/手动射击模式 */
	void ToggleFireMode();

	/** 获取当前是否为自动射击模式 */
	UFUNCTION(BlueprintPure, Category = "Combat")
	FORCEINLINE bool IsAutoFireMode() const { return bIsAutoFireMode; }

	// ==================== 面具系统 ====================
	
	/** 切换面具状态 */
	void ChangeMaskState();
	
	/** 获取当前面具状态 */
	UFUNCTION(BlueprintPure, Category = "Mask")
	FORCEINLINE bool GetMaskState() const { return bMaskActive; }

	/** 蓝图事件：面具状态改变时触发 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Mask|UI")
	void OnMaskStateChanged(bool bIsRed);

	/** 蓝图事件：射击时触发闪白特效 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Mask|UI")
	void OnFireFlashTriggered();

	// ==================== 体力系统 ====================
	
	/** 开始冲刺 */
	void StartSprint();
	
	/** 停止冲刺 */
	void StopSprint();
	
	/** 设置移动速度 */
	void SetMaxSpeed(float NewSpeed);
	
	/** 获取当前体力百分比 */
	UFUNCTION(BlueprintPure, Category = "SP")
	float GetSPPercent() const { return MaxSP > 0.0f ? CurrentSP / MaxSP : 0.0f; }

	// ==================== 调试功能 ====================
	
	/** 调试：回满血量 */
	UFUNCTION(BlueprintCallable, Category = "Debug")
	void HealToFull();

protected:
	virtual void BeginPlay() override;

	// ==================== 相机组件 ====================
	
	/** 弹簧臂组件 - 控制摄像机与角色的距离和碰撞 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;
	
	/** 摄像机组件 - 渲染玩家视角 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	// ==================== 武器系统配置 ====================
	
	/** 初始武器类 */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TSubclassOf<AWeapon> StarterWeaponClass;

	/** 当前装备的武器实例 */
	UPROPERTY()
	TObjectPtr<AWeapon> CurrentWeapon;

	// ==================== 节奏系统配置 ====================
	
	/** 一个节拍周期的时长（秒） */
	UPROPERTY(EditDefaultsOnly, Category = "Rhythm", meta = (ClampMin = "0.1"))
	float BeatDuration = 1.0f;
	
	/** 判定窗口的容差时间（秒） */
	UPROPERTY(EditDefaultsOnly, Category = "Rhythm", meta = (ClampMin = "0.01"))
	float BeatTolerance = 0.25f;
	
	/** 当前节拍时间 */
	float CurrentBeatTime = 0.0f;

	// ==================== 战斗系统配置 ====================
	
	/** 玩家基础攻击力 */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Damage")
	float PlayerAttack = 25.0f;

	/** 伤害平衡常数 */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Damage")
	float BalanceConstant = 1.0f;

	/** 连续射击计数 */
	int32 SequentialShotCount = 0;

	/** 连击重置时间 */
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Combo")
	float ComboResetTime = 1.5f;

	// ==================== 体力系统配置 ====================
	
	/** 最大体力值 */
	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float MaxSP = 100.0f;
	
	/** 当前体力值 */
	UPROPERTY(BlueprintReadOnly, Category = "SP")
	float CurrentSP = 100.0f;

	/** 冲刺时的体力消耗速率（每秒） */
	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float SprintConsumptionRate = 16.67f;

	/** 体力自然恢复速率（每秒） */
	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float SPRegenRate = 10.0f;

	/** 卡点射击获得的体力 */
	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float OnBeatSPGain = 10.0f;

	/** 未卡点射击消耗的体力 */
	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float OffBeatSPCost = 10.0f;

	// ==================== 面具系统 ====================
	
	/** 面具激活状态 */
	UPROPERTY(BlueprintReadOnly, Category = "Mask")
	uint8 bMaskActive : 1;

private:
	/** 执行实际的射击逻辑 */
	void ExecuteFire();
	
	/** 重置连击计数 */
	void ResetShotCount();
	
	/** 获取当前连击的伤害倍率 */
	float GetDamageMultiplier() const;
	
	/** 更新体力系统 */
	void UpdateStamina(float DeltaTime);
	
	/** 广播体力值变化 */
	void BroadcastSPUpdate();
	
	/** 检测附近敌人并更新警告UI */
	void UpdateEnemyProximityWarning();
	
	/** 处理生命值变化事件 */
	UFUNCTION()
	void HandleHealthChanged(float CurrentHealth);

	// ==================== 运行时状态 ====================
	
	/** 是否正在冲刺 */
	uint8 bIsSprinting : 1;
	
	/** 是否为自动射击模式 */
	uint8 bIsAutoFireMode : 1;
	
	/** 开火输入是否被按住 */
	uint8 bIsFireInputHeld : 1;
	
	/** 当前节拍是否已射击（防止同一节拍重复射击） */
	uint8 bHasFiredThisBeat : 1;

	// ==================== 计时器句柄 ====================
	
	/** 延迟开火计时器 */
	FTimerHandle FireTimerHandle;
	
	/** 连击重置计时器 */
	FTimerHandle ComboResetTimerHandle;
};
