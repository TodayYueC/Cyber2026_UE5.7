// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/CharacterBase.h"
#include "EnemyCharacter.generated.h"

/**
 * 
 */
UCLASS()
class CYBER2026_API AEnemyCharacter : public ACharacterBase
{
	GENERATED_BODY()
public:
	AEnemyCharacter();
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visibility")
	bool bVisibleUnderMask = true;

	UFUNCTION()
	void HandleVisibleChange(bool bNewMaskState);

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	//virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	// UPROPERTY(VisibleAnywhere)
	// class USphereComponent* BirdCollision;
	// UPROPERTY(VisibleAnywhere)
	// class USkeletalMeshComponent* MeshComponent;
	
	UPROPERTY(BlueprintReadWrite,Category="EnemyState")
	float EnemyMoveSpeed = 0.f;
	UPROPERTY(BlueprintReadWrite,Category="EnemyState")
	float EnemyAttackRange = 0.f;
	UPROPERTY(BlueprintReadWrite,Category="EnemyState")
	float EnemyMaxHP = 100.f;
	UPROPERTY(BlueprintReadWrite,Category="EnemyState")
	float EnemyHP = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "EnemyState")
	float EnemyDefense = 5.0f;
	
	UPROPERTY()
	class AEnemyController* EnemyController;
	
};
