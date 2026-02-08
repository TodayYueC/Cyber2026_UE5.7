 // Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Character/CharacterBase.h"
#include "EnemyCharacter.generated.h"

/**
 * AEnemyCharacter - 敌人角色基类
 * 
 * 实现敌人的可见性系统和死亡连锁效果。
 * 
 * 主要功能：
 * - 面具可见性：根据玩家面具状态决定是否可见
 * - 死亡连锁：死亡时对周围敌人造成伤害
 * - AI控制：使用AEnemyController进行AI行为
 */
UCLASS()
class CYBER2026_API AEnemyCharacter : public ACharacterBase
{
	GENERATED_BODY()

public:
	AEnemyCharacter();

	//~ Begin AActor Interface
	virtual void Tick(float DeltaTime) override;
	//~ End AActor Interface

	//~ Begin ACharacterBase Interface
	virtual void Death() override;
	//~ End ACharacterBase Interface

	// ==================== 战斗属性 ====================
	
	/** 敌人移动速度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float MoveSpeed = 0.0f;
	
	/** 敌人攻击范围 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float AttackRange = 0.0f;
	
	/** 敌人防御力 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Combat")
	float Defense = 5.0f;

protected:
	virtual void BeginPlay() override;

	// ==================== 可见性系统 ====================
	
	/** 此敌人在红色面具下是否可见 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy|Visibility")
	uint8 bVisibleUnderRedMask : 1;

private:
	/** 处理玩家面具状态变化 */
	UFUNCTION()
	void HandleMaskStateChange(bool bNewMaskState);
};
