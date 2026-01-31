// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/HealthComponent.h"
#include "Subsystem/DelegatesSubsystem.h"
#include "Engine/GameInstance.h"

// Sets default values for this component's properties
UHealthComponent::UHealthComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;
	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;
	// ...
}


// Called when the game starts
void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

}

void UHealthComponent::SetCurrentHealth(float NewHealth)
{
	CurrentHealth = FMath::Clamp(NewHealth, 0.0f, MaxHealth);
	GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>()->CurrentHealthDelegate.ExecuteIfBound(CurrentHealth);
}

void UHealthComponent::TakeDamage(float DamageAmount)
{
	CurrentHealth -= DamageAmount;
	if (CurrentHealth < 0.0f)
	{
		CurrentHealth = 0.0f;
	}
	GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>()->CurrentHealthDelegate.ExecuteIfBound(CurrentHealth);
}


