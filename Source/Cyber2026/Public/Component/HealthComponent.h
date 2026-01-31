// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChangedDelegate, float, CurrentHealth);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CYBER2026_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHealthComponent();
	
	float CurrentHealth;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnHealthChangedDelegate OnHealthChanged;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	UPROPERTY(EditDefaultsOnly, Category="Health")
	float MaxHealth = 100.0f;

public:	
	
	UFUNCTION(BlueprintCallable, Category="Health")
	FORCEINLINE float GetCurrentHealth() const { return CurrentHealth; }
	
	UFUNCTION(BlueprintCallable, Category="Health")
	FORCEINLINE float GetMaxHealth() const { return MaxHealth; }
		
	UFUNCTION(BlueprintCallable, Category="Health")
	void SetCurrentHealth(float NewHealth);
	
	UFUNCTION(BlueprintCallable, Category="Health")
	void TakeDamage(float DamageAmount);
};
