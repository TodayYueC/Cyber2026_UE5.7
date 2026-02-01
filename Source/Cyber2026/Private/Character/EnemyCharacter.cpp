// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/EnemyCharacter.h"

#include "Character/Hero.h"
#include "System/EnemyController.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystem/DelegatesSubsystem.h"

AEnemyCharacter::AEnemyCharacter()
{
	// MeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMeshComponent"));
	// MeshComponent->SetupAttachment(RootComponent);
	// BirdCollision = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	// BirdCollision->SetupAttachment(RootComponent);
	// 在角色类的构造函数中
	
	AIControllerClass = AEnemyController::StaticClass();
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	if (GetWorld() && GetWorld()->GetGameInstance())
	{
		if (UDelegatesSubsystem* DelegatesSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
		{
			DelegatesSubsystem->VisibleChangeDelegate.AddDynamic(this, &AEnemyCharacter::HandleVisibleChange);
		}
	}

	// Initial check
	if (GetWorld())
	{
		if (AHero* PlayerHero = Cast<AHero>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
		{
			HandleVisibleChange(PlayerHero->GetMask());
		}
	}
}

void AEnemyCharacter::HandleVisibleChange(bool bNewMaskState)
{
	// If bVisibleUnderMask matches bNewMaskState, show the enemy; otherwise hide it.
	bool bShouldBeVisible = (bVisibleUnderMask == bNewMaskState);
	SetActorHiddenInGame(!bShouldBeVisible);
	SetActorEnableCollision(bShouldBeVisible);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
