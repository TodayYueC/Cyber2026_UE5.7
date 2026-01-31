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
	float FireDamage = 20.0f;
	
	float CurrentFireDamage;
public:	
	virtual void Tick(float DeltaTime) override;
	
	void Fire();
	
	void ChangebMask();

	
private:
	void ExecuteFire();

	FTimerHandle FireTimerHandle;
};
