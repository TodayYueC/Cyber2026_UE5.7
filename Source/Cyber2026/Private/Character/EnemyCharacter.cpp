// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/EnemyCharacter.h"

#include "Components/SphereComponent.h"
#include "System/EnemyController.h"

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
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
