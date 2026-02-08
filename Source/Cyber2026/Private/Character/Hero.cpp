// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "Character/Hero.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

#include "Weapon/Weapon.h"
#include "Component/HealthComponent.h"
#include "Subsystem/DelegatesSubsystem.h"
#include "System/HeroController.h"
#include "Character/EnemyCharacter.h"

namespace HeroConstants
{
	// 移动速度
	constexpr float DefaultWalkSpeed = 300.0f;
	constexpr float SprintSpeed = 600.0f;
	
	// 相机设置
	constexpr float SpringArmLength = 180.0f;
	constexpr float InitialPitch = -20.0f;
	
	// 节奏射击
	constexpr float AutoFireWindowTolerance = 0.05f;
	
	// 敌人检测
	constexpr float EnemyProximityWarningDistance = 300.0f;
}

AHero::AHero()
	: bMaskActive(true)
	, bIsSprinting(false)
	, bIsAutoFireMode(false)
	, bIsFireInputHeld(false)
	, bHasFiredThisBeat(false)
{
	// 开启Tick（Hero需要每帧更新节奏和体力系统）
	PrimaryActorTick.bCanEverTick = true;

	// 配置移动组件
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = HeroConstants::DefaultWalkSpeed;
		Movement->bOrientRotationToMovement = false;
	}

	// 创建并配置弹簧臂组件
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = HeroConstants::SpringArmLength;
	SpringArm->SocketOffset = FVector(0.0f, 65.0f, 60.0f);
	SpringArm->bDoCollisionTest = true;
	SpringArm->bUsePawnControlRotation = true;

	// 创建并配置摄像机组件
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
	Camera->SetRelativeLocation(FVector::ZeroVector);
	Camera->bUsePawnControlRotation = false;

	// 配置控制器旋转设置
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// 调整骨骼网格体位置使其与胶囊体对齐
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		MeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
	}

	// 初始化节奏系统
	BeatDuration = 1.0f;
	BeatTolerance = 0.25f;
	CurrentBeatTime = BeatDuration / 2.0f;

	// 初始化体力系统
	CurrentSP = MaxSP;
}

void AHero::BeginPlay()
{
	Super::BeginPlay();

	// 绑定生命值变化事件
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &AHero::HandleHealthChanged);
	}

	// 生成初始武器
	if (StarterWeaponClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = GetInstigator();

		CurrentWeapon = GetWorld()->SpawnActor<AWeapon>(StarterWeaponClass, SpawnParams);
		if (CurrentWeapon)
		{
			CurrentWeapon->AttachToComponent(
				GetMesh(), 
				FAttachmentTransformRules::SnapToTargetNotIncludingScale, 
				TEXT("WeaponSocket")
			);
		}
	}

	// 初始化面具UI状态
	OnMaskStateChanged(bMaskActive);
}

void AHero::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 更新节奏系统
	const float OldBeatTime = CurrentBeatTime;
	CurrentBeatTime += DeltaTime;

	if (CurrentBeatTime >= BeatDuration)
	{
		CurrentBeatTime -= BeatDuration;
	}

	// 在节拍中点重置开火权（防止一个判定窗口内双连发）
	const float ResetPoint = BeatDuration * 0.5f;
	if (OldBeatTime < ResetPoint && CurrentBeatTime >= ResetPoint)
	{
		bHasFiredThisBeat = false;
	}

	// 自动射击模式逻辑
	if (bIsAutoFireMode && bIsFireInputHeld && !bHasFiredThisBeat)
	{
		const bool bInAutoFireWindow = 
			CurrentBeatTime <= HeroConstants::AutoFireWindowTolerance || 
			CurrentBeatTime >= BeatDuration - HeroConstants::AutoFireWindowTolerance;
		
		if (bInAutoFireWindow)
		{
			bHasFiredThisBeat = true;
			ExecuteFire();
		}
	}

	// 更新体力系统
	UpdateStamina(DeltaTime);
	
	// 广播体力值
	BroadcastSPUpdate();

	// 更新敌人接近警告
	UpdateEnemyProximityWarning();
}

void AHero::Fire()
{
	bIsFireInputHeld = true;

	// 自动模式下长按逻辑由Tick处理
	if (bIsAutoFireMode)
	{
		return;
	}

	// 防止同一节拍重复射击
	if (bHasFiredThisBeat)
	{
		return;
	}

	// 检查是否在判定窗口内
	const bool bIsLateHit = CurrentBeatTime <= BeatTolerance;
	const bool bIsEarlyHit = CurrentBeatTime >= BeatDuration - BeatTolerance;

	if (bIsLateHit)
	{
		// Late Hit - 立即开火
		bHasFiredThisBeat = true;
		SequentialShotCount++;
		GetWorldTimerManager().SetTimer(ComboResetTimerHandle, this, &AHero::ResetShotCount, ComboResetTime, false);
		
		// 卡点奖励体力
		CurrentSP = FMath::Clamp(CurrentSP + OnBeatSPGain, 0.0f, MaxSP);
		
		ExecuteFire();
	}
	else if (bIsEarlyHit)
	{
		// Early Hit - 延迟到节拍点开火
		bHasFiredThisBeat = true;
		SequentialShotCount++;
		GetWorldTimerManager().SetTimer(ComboResetTimerHandle, this, &AHero::ResetShotCount, ComboResetTime, false);
		
		// 卡点奖励体力
		CurrentSP = FMath::Clamp(CurrentSP + OnBeatSPGain, 0.0f, MaxSP);

		const float TimeToBeat = BeatDuration - CurrentBeatTime;
		if (TimeToBeat <= 0.01f)
		{
			ExecuteFire();
		}
		else
		{
			GetWorldTimerManager().SetTimer(FireTimerHandle, this, &AHero::ExecuteFire, TimeToBeat, false);
		}
	}
	else
	{
		// MISS - 节奏不对
		UE_LOG(LogTemp, Log, TEXT("MISS! Incorrect Rhythm. CurrentBeatTime: %f"), CurrentBeatTime);
		
		// 惩罚扣除体力
		CurrentSP = FMath::Clamp(CurrentSP - OffBeatSPCost, 0.0f, MaxSP);
		
		ResetShotCount();
	}
}

void AHero::StopFire()
{
	bIsFireInputHeld = false;
}

void AHero::ToggleFireMode()
{
	bIsAutoFireMode = !bIsAutoFireMode;
	UE_LOG(LogTemp, Warning, TEXT("Fire Mode: %s"), bIsAutoFireMode ? TEXT("AUTO") : TEXT("MANUAL"));
}

void AHero::ChangeMaskState()
{
	bMaskActive = !bMaskActive;
	OnMaskStateChanged(bMaskActive);
}

void AHero::SetMaxSpeed(float NewSpeed)
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = NewSpeed;
	}
}

void AHero::StartSprint()
{
	// 需要超过50%体力才能开始冲刺
	if (CurrentSP > MaxSP * 0.5f)
	{
		bIsSprinting = true;
		SetMaxSpeed(HeroConstants::SprintSpeed);
	}
}

void AHero::StopSprint()
{
	bIsSprinting = false;
	SetMaxSpeed(HeroConstants::DefaultWalkSpeed);
}

void AHero::ExecuteFire()
{
	if (!CurrentWeapon)
	{
		return;
	}

	CurrentWeapon->Fire(PlayerAttack, GetDamageMultiplier(), BalanceConstant);
	
	// 触发蓝图闪白事件
	OnFireFlashTriggered();

	// 全局广播开火事件
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->OnFireFlashDelegate.Broadcast();
		}
	}
}

void AHero::ResetShotCount()
{
	SequentialShotCount = 0;
	UE_LOG(LogTemp, Log, TEXT("Combo Reset"));
}

float AHero::GetDamageMultiplier() const
{
	// 连击伤害倍率表
	if (SequentialShotCount >= 40) return 2.0f;
	if (SequentialShotCount >= 20) return 1.4f;
	if (SequentialShotCount >= 10) return 1.2f;
	if (SequentialShotCount >= 5)  return 1.1f;
	return 1.0f;
}

void AHero::UpdateStamina(float DeltaTime)
{
	if (bIsSprinting)
	{
		CurrentSP -= SprintConsumptionRate * DeltaTime;
		if (CurrentSP <= 0.0f)
		{
			CurrentSP = 0.0f;
			StopSprint();
		}
	}
	else
	{
		CurrentSP = FMath::Min(CurrentSP + SPRegenRate * DeltaTime, MaxSP);
	}
}

void AHero::BroadcastSPUpdate()
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->CurrentSPDelegate.Broadcast(GetSPPercent());
		}
	}
}

void AHero::UpdateEnemyProximityWarning()
{
	AHeroController* PC = Cast<AHeroController>(GetController());
	if (!PC)
	{
		return;
	}

	// 检测3米范围内是否有敌人
	bool bEnemyNearby = false;
	
	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), FoundEnemies);
	
	for (const AActor* EnemyActor : FoundEnemies)
	{
		if (IsValid(EnemyActor) && 
			GetDistanceTo(EnemyActor) <= HeroConstants::EnemyProximityWarningDistance)
		{
			bEnemyNearby = true;
			break;
		}
	}

	PC->SetWarningUI(bEnemyNearby);
}

void AHero::HandleHealthChanged(float CurrentHealth)
{
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			const float MaxHP = HealthComponent ? HealthComponent->GetMaxHealth() : 100.0f;
			DS->CurrentHealthDelegate.Broadcast(CurrentHealth / MaxHP);
		}
	}
}

void AHero::HealToFull()
{
	if (HealthComponent)
	{
		HealthComponent->SetCurrentHealth(HealthComponent->GetMaxHealth());
	}
}

void AHero::Death()
{
	AHeroController* PC = Cast<AHeroController>(GetController());

	// 播放死亡特效
	if (DeathParticle)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(), DeathParticle, GetActorLocation(), GetActorRotation(), FVector(1.0f / 9.0f));
	}
	
	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}

	// 延迟显示结算UI
	if (PC)
	{
		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, PC, &AHeroController::ShowSettlementUI, 1.0f, false);
	}

	// 禁用输入和移动
	DetachFromControllerPendingDestroy();
	
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->DisableMovement();
	}
	
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetLifeSpan(1.5f);
}

float AHero::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, 
	AController* EventInstigator, AActor* DamageCauser)
{
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	
	// 受伤时显示受伤UI
	if (ActualDamage > 0.0f)
	{
		if (AHeroController* PC = Cast<AHeroController>(GetController()))
		{
			PC->ShowHurtUI();
		}
	}
	
	return ActualDamage;
}
