// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Weapon.generated.h"

class UStaticMeshComponent;
class USoundBase;
class UNiagaraSystem;

/**
 * AWeapon - 武器基类
 * 
 * 实现射线检测射击、伤害计算和视觉/音效反馈。
 * 
 * 伤害公式：
 * FinalDamage = (PlayerAttack - EnemyDefense) * BalanceConstant * Multiplier * RandomFactor
 * 
 * 其中：
 * - PlayerAttack: 玩家基础攻击力
 * - EnemyDefense: 敌人防御力
 * - BalanceConstant: 平衡常数
 * - Multiplier: 连击伤害倍率
 * - RandomFactor: 随机浮动 (0.9 - 1.1)
 */
UCLASS()
class CYBER2026_API AWeapon : public AActor
{
	GENERATED_BODY()

public:
	AWeapon();

	//~ Begin AActor Interface
	virtual void Tick(float DeltaTime) override;
	//~ End AActor Interface

	/**
	 * 执行射击
	 * @param PlayerAttack 玩家基础攻击力
	 * @param Multiplier 连击伤害倍率
	 * @param BalanceConstant 伤害平衡常数
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void Fire(float PlayerAttack, float Multiplier, float BalanceConstant);

protected:
	virtual void BeginPlay() override;

	// ==================== 组件 ====================
	
	/** 武器网格体 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	// ==================== 武器属性 ====================
	
	/** 射击距离 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Stats", meta = (ClampMin = "100.0"))
	float Range = 10000.0f;

	// ==================== 音效配置 ====================
	
	/** 命中敌人时播放的音效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> HitSound;

	/** 未命中时播放的音效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> MissSound;

	// ==================== 视觉特效配置 ====================
	
	/** 枪口火焰特效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|VFX")
	TObjectPtr<UNiagaraSystem> MuzzleFlash;

	/** 击中特效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|VFX")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

private:
	/**
	 * 执行射线检测
	 * @param OutHitResult 输出命中结果
	 * @return 是否命中
	 */
	bool PerformLineTrace(FHitResult& OutHitResult) const;

	/** 播放枪口特效 */
	void PlayMuzzleFlash();

	/** 播放击中特效 */
	void PlayImpactEffect(const FHitResult& HitResult);
};
