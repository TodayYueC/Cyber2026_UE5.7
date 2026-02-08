// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "Weapon/Weapon.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "DrawDebugHelpers.h"

#include "Character/EnemyCharacter.h"

namespace WeaponConstants
{
	/** 伤害随机浮动范围 */
	constexpr float DamageRandomMin = 0.9f;
	constexpr float DamageRandomMax = 1.1f;
	
	/** 调试线显示时间 */
	constexpr float DebugLineLifetime = 1.0f;
	constexpr float DebugLineThickness = 0.15f;
}

AWeapon::AWeapon()
{
	// 武器不需要每帧更新
	PrimaryActorTick.bCanEverTick = false;

	// 创建武器网格体组件
	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	RootComponent = WeaponMesh;
}

void AWeapon::BeginPlay()
{
	Super::BeginPlay();
}

void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AWeapon::Fire(float PlayerAttack, float Multiplier, float BalanceConstant)
{
	// 播放枪口特效
	PlayMuzzleFlash();

	// 执行射线检测
	FHitResult HitResult;
	const bool bHit = PerformLineTrace(HitResult);

	if (bHit)
	{
		AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(HitResult.GetActor());

		if (Enemy)
		{
			// 命中敌人 - 播放命中音效
			if (HitSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, HitSound, HitResult.Location);
			}

			// 播放击中特效
			PlayImpactEffect(HitResult);

			// 计算并造成伤害
			const float EnemyDefense = Enemy->Defense;
			float BaseDamage = (PlayerAttack - EnemyDefense) * BalanceConstant;
			BaseDamage = FMath::Max(BaseDamage, 0.0f);

			const float RandomFactor = FMath::FRandRange(
				WeaponConstants::DamageRandomMin, 
				WeaponConstants::DamageRandomMax
			);
			const float FinalDamage = BaseDamage * Multiplier * RandomFactor;

			// 获取控制器并造成伤害
			AController* InstigatorController = nullptr;
			if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
			{
				InstigatorController = OwnerPawn->GetController();
			}

			UGameplayStatics::ApplyDamage(
				Enemy, 
				FinalDamage, 
				InstigatorController, 
				this, 
				nullptr
			);
		}
		else
		{
			// 命中非敌人物体 - 播放未命中音效
			if (MissSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, MissSound, HitResult.Location);
			}
		}
	}
	else
	{
		// 完全未命中 - 在射线终点播放未命中音效
		if (MissSound)
		{
			// 获取射线终点位置
			const APlayerController* PC = GetWorld()->GetFirstPlayerController();
			if (PC)
			{
				FVector CameraLoc;
				FRotator CameraRot;
				PC->GetPlayerViewPoint(CameraLoc, CameraRot);
				const FVector TraceEnd = CameraLoc + (CameraRot.Vector() * Range);
				
				UGameplayStatics::PlaySoundAtLocation(this, MissSound, TraceEnd);
			}
		}
	}
}

bool AWeapon::PerformLineTrace(FHitResult& OutHitResult) const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return false;
	}

	// 从摄像机位置发射射线
	FVector CameraLoc;
	FRotator CameraRot;
	PC->GetPlayerViewPoint(CameraLoc, CameraRot);

	const FVector TraceStart = CameraLoc;
	const FVector TraceEnd = TraceStart + (CameraRot.Vector() * Range);

	// 配置碰撞查询参数
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(GetOwner());

	const bool bHit = GetWorld()->LineTraceSingleByChannel(
		OutHitResult, 
		TraceStart, 
		TraceEnd, 
		ECC_Visibility, 
		Params
	);

	// 绘制调试线
#if ENABLE_DRAW_DEBUG
	DrawDebugLine(
		GetWorld(), 
		TraceStart, 
		TraceEnd, 
		bHit ? FColor::Green : FColor::Red, 
		false, 
		WeaponConstants::DebugLineLifetime, 
		0, 
		WeaponConstants::DebugLineThickness
	);
#endif

	return bHit;
}

void AWeapon::PlayMuzzleFlash()
{
	if (MuzzleFlash && WeaponMesh)
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			MuzzleFlash, 
			WeaponMesh, 
			TEXT("MuzzleFlashSocket"), 
			FVector::ZeroVector, 
			FRotator::ZeroRotator, 
			EAttachLocation::SnapToTarget, 
			true
		);
	}
}

void AWeapon::PlayImpactEffect(const FHitResult& HitResult)
{
	if (ImpactEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), 
			ImpactEffect, 
			HitResult.Location, 
			HitResult.ImpactNormal.Rotation()
		);
	}
}

