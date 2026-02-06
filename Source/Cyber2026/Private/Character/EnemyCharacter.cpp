// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/EnemyCharacter.h"

#include "Character/Hero.h"
#include "System/EnemyController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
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
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AEnemyCharacter::Death()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;

	// 设置检测的对象类型为 Pawn
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	// 忽略自身
	TArray<AActor*> IgnoreActors;
	IgnoreActors.Add(this);

	TArray<AActor*> OutActors;

	// 搜索半径 1米（100单位）内的所有 AEnemyCharacter
	bool bHasOverlap = UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		GetActorLocation(),
		100.0f, // 1米半径
		ObjectTypes,
		AEnemyCharacter::StaticClass(), // 关键：只过滤敌人类型
		IgnoreActors,
		OutActors
	);

	if (bHasOverlap)
	{
		for (AActor* OverlappedActor : OutActors)
		{
			// 对检测到的每个敌人施加 50 点伤害
			UGameplayStatics::ApplyDamage(
				OverlappedActor,
				50.0f,
				GetController(),
				this,
				UDamageType::StaticClass()
			);
		}
	}

	// 执行基类的死亡逻辑（特效、音效、销毁）
	Super::Death();
}