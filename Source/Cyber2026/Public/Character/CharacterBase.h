// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CharacterBase.generated.h"

class UHealthComponent;
class USoundBase;
class UNiagaraSystem;

/**
 * ACharacterBase - 所有游戏角色的基类
 * 
 * 提供基础的生命值管理、伤害处理和死亡逻辑。
 * Hero（玩家角色）和 EnemyCharacter（敌人）都继承自此类。
 */
UCLASS(Abstract)
class CYBER2026_API ACharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	ACharacterBase();

	//~ Begin AActor Interface
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, 
		AController* EventInstigator, AActor* DamageCauser) override;
	//~ End AActor Interface

	//~ Begin APawn Interface
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	//~ End APawn Interface

	/** 处理角色死亡逻辑，可被子类重写以添加特定行为 */
	UFUNCTION(BlueprintCallable, Category = "Character|Death")
	virtual void Death();

	/** 检查角色是否已死亡 */
	UFUNCTION(BlueprintPure, Category = "Character|Health")
	FORCEINLINE bool IsDead() const { return bIsDead; }

protected:
	virtual void BeginPlay() override;

	/** 生命值组件 - 管理角色的HP */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	/** 死亡时播放的音效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Death")
	TObjectPtr<USoundBase> DeathSound;

	/** 死亡时生成的粒子特效 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Death")
	TObjectPtr<UNiagaraSystem> DeathParticle;

	/** 角色是否已死亡的标志 */
	UPROPERTY(BlueprintReadOnly, Category = "Character|Health")
	uint8 bIsDead : 1;
};
