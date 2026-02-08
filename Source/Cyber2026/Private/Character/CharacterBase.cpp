// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "Character/CharacterBase.h"
#include "Component/HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

ACharacterBase::ACharacterBase()
	: bIsDead(false)
{
	// 基类默认不需要每帧更新，子类可根据需要开启
	PrimaryActorTick.bCanEverTick = false;

	// 创建生命值组件
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
}

void ACharacterBase::BeginPlay()
{
	Super::BeginPlay();
}

void ACharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ACharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

float ACharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, 
	AController* EventInstigator, AActor* DamageCauser)
{
	// 已死亡的角色不再受到伤害
	if (bIsDead)
	{
		return 0.0f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	
	if (HealthComponent)
	{
		HealthComponent->TakeDamage(ActualDamage);
		
		// 检查是否死亡
		if (HealthComponent->GetCurrentHealth() <= 0.0f)
		{
			Death();
		}
	}
	
	return ActualDamage;
}

void ACharacterBase::Death()
{
	// 防止重复调用
	if (bIsDead || IsPendingKillPending())
	{
		return;
	}

	bIsDead = true;

	// 播放死亡粒子特效
	if (DeathParticle)
	{
		constexpr float ParticleScale = 1.0f / 9.0f;
		if (UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), DeathParticle, GetActorLocation(), GetActorRotation(), FVector(ParticleScale)))
		{
			NiagaraComp->SetCustomTimeDilation(3.0f);
		}
	}

	// 播放死亡音效
	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}

	Destroy();
}
