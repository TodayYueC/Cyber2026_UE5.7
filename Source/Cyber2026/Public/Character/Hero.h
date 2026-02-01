// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/CharacterBase.h"
#include "Hero.generated.h"

/**
 * 
 */
UCLASS()
class CYBER2026_API AHero : public ACharacterBase
{
	GENERATED_BODY()
private:
	// 弹簧臂组件，用于控制摄像机与角色的距离和碰撞
	UPROPERTY(VisibleAnywhere, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* SpringArm;
	// 摄像机组件，用于渲染画面
	UPROPERTY(VisibleAnywhere, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* Camera;
	

public:
	// Sets default values for this character's properties
	AHero();
	
	UPROPERTY(EditDefaultsOnly,Category = time)	
	float TapTime;
	
	UPROPERTY(EditDefaultsOnly,Category = time)
	float DelayTime;
	
	float CurrentTapTime;
	
	
	UPROPERTY(BlueprintReadOnly, Category = "Mask")
	bool bMask = true;
	
	UFUNCTION(BlueprintCallable, BlueprintPure,Category = "Mask")
	FORCEINLINE bool GetMask ()  { return bMask; }

protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TSubclassOf<class AWeapon> StarterWeaponClass;

	UPROPERTY()
	AWeapon* CurrentWeapon;
	
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float PlayerAttack = 25.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float BalanceConstant = 1.0f;

	int32 SequentialShotCount = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float ShotCountResetTime = 1.5f;

	FTimerHandle ResetShotCountTimer;

	void ResetShotCount();

	float GetDamageMultiplier() const;
	
	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float MaxSP;  
	
	UPROPERTY(BlueprintReadOnly, Category = "SP")
	float CurrentSP;

	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float SprintConsumptionRate = 16.67f; // 100 / 6

	UPROPERTY(EditDefaultsOnly, Category = "SP")
	float SPRegenRate = 10.0f;

	bool bIsSprinting;

public:	
	virtual void Tick(float DeltaTime) override;
	
	void Fire();
	
	void ChangebMask();
	
	void SetMaxSpeed(float NewSpeed);

	void StartSprint();
	void StopSprint();

	UFUNCTION(BlueprintPure, Category = "SP")
	float GetSPPercent() const { return CurrentSP / MaxSP; }

private:
	void ExecuteFire();

	UFUNCTION()
	void HandleHealthChanged(float CurrentHealth);

	FTimerHandle FireTimerHandle;

	bool bHasFiredThisBeat;
};
