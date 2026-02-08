// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "Character/EnemyCharacter.h"

#include "Character/Hero.h"
#include "System/EnemyController.h"
#include "Subsystem/DelegatesSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"

namespace EnemyConstants
{
	/** 死亡连锁伤害范围（1米） */
	constexpr float ChainDeathRadius = 100.0f;
	
	/** 死亡连锁伤害值 */
	constexpr float ChainDeathDamage = 50.0f;
}

AEnemyCharacter::AEnemyCharacter()
	: bVisibleUnderRedMask(true)
{
	AIControllerClass = AEnemyController::StaticClass();
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 订阅面具状态变化事件
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->VisibleChangeDelegate.AddDynamic(this, &AEnemyCharacter::HandleMaskStateChange);
		}
	}

	// 根据当前面具状态初始化可见性
	if (const AHero* PlayerHero = Cast<AHero>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
	{
		HandleMaskStateChange(PlayerHero->GetMaskState());
	}
}

void AEnemyCharacter::HandleMaskStateChange(bool bNewMaskState)
{
	// 如果敌人的可见性标志与面具状态匹配，则显示；否则隐藏
	const bool bShouldBeVisible = (bVisibleUnderRedMask == bNewMaskState);
	SetActorHiddenInGame(!bShouldBeVisible);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AEnemyCharacter::Death()
{
	// 防止重复调用
	if (IsDead() || IsPendingKillPending())
	{
		return;
	}

	// ⚠️ 关键步骤1：立即设置死亡标志，防止连锁伤害导致的无限递归
	// 当连锁伤害回到已死亡的敌人时，TakeDamage() 会检查 bIsDead 并直接返回 0
	bIsDead = true;

	// ⚠️ 关键步骤2：执行连锁伤害逻辑（此时 Actor 还未销毁，可以正常获取位置等信息）
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	TArray<AActor*> IgnoreActors;
	IgnoreActors.Add(this);

	TArray<AActor*> OverlappedActors;

	const bool bHasOverlap = UKismetSystemLibrary::SphereOverlapActors(
		GetWorld(),
		GetActorLocation(),
		EnemyConstants::ChainDeathRadius,
		ObjectTypes,
		AEnemyCharacter::StaticClass(),
		IgnoreActors,
		OverlappedActors
	);

	if (bHasOverlap)
	{
		for (AActor* OverlappedActor : OverlappedActors)
		{
			if (IsValid(OverlappedActor))
			{
				UGameplayStatics::ApplyDamage(
					OverlappedActor,
					EnemyConstants::ChainDeathDamage,
					GetController(),
					this,
					UDamageType::StaticClass()
				);
			}
		}
	}

	// ⚠️ 关键步骤3：播放死亡特效和音效，然后销毁
	// 注意：不能调用 Super::Death()，因为它会检查 bIsDead 并提前返回
	// 我们需要手动复制基类的特效/音效/销毁逻辑
	if (DeathParticle)
	{
		constexpr float ParticleScale = 1.0f / 9.0f;
		if (UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), DeathParticle, GetActorLocation(), GetActorRotation(), FVector(ParticleScale)))
		{
			NiagaraComp->SetCustomTimeDilation(3.0f);
		}
	}

	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}

	Destroy();
}