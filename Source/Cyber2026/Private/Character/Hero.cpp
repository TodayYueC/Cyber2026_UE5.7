// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Hero.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Weapon/Weapon.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Component/HealthComponent.h"
#include "Subsystem/DelegatesSubsystem.h"
#include "System/HeroController.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Character/EnemyCharacter.h"

AHero::AHero()
{
	GetCharacterMovement()->MaxWalkSpeed = 300.0f;
	
	PrimaryActorTick.bCanEverTick = true;
	//摄像机与弹簧臂
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	SpringArm->SetupAttachment(RootComponent);
	Camera->SetupAttachment(SpringArm);
	// 设置摄像机位置
	Camera->SetRelativeLocation(FVector::ZeroVector);
	SpringArm->TargetArmLength = 180.0f;
	SpringArm->SocketOffset = FVector(0.0f, 65.0f, 60.0f);
	SpringArm->bDoCollisionTest = false;
	
	// 旋转逻辑
	SpringArm->bUsePawnControlRotation = true;
	Camera->bUsePawnControlRotation = false;

	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	

	// 朝向移动方向
	GetCharacterMovement()->bOrientRotationToMovement = false;
	
	// 调整骨骼网格体的相对旋转和位置，使其与胶囊体对齐
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));

	// 设置角色旋转速率
	// GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	TapTime = 1.0f;
	DelayTime = 0.25f;
	CurrentTapTime = DelayTime/2.0f;
	
	bMask = true;
	
	MaxSP = 100.0f;
	CurrentSP = MaxSP;
	bIsSprinting = false;

	bHasFiredThisBeat = false;

	SequentialShotCount = 0;
	ShotCountResetTime = 1.5f; 

	bIsAutoFireMode = false;
	bIsFireInputHeld = false;
}

void AHero::BeginPlay()
{
	Super::BeginPlay();
	
	if (HealthComponent)
	{
		HealthComponent->OnHealthChanged.AddDynamic(this, &AHero::HandleHealthChanged);
	}

	if (StarterWeaponClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = GetInstigator();

		CurrentWeapon = GetWorld()->SpawnActor<AWeapon>(StarterWeaponClass, SpawnParams);
		if (CurrentWeapon)
		{
			CurrentWeapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("WeaponSocket"));
		}
	}

	// 初始面具UI状态设置
	OnMaskStateChanged(bMask);
}

void AHero::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	float OldTapTime = CurrentTapTime;
	CurrentTapTime += DeltaTime;
	
	if (CurrentTapTime >= TapTime)
	{
		CurrentTapTime -= TapTime;
	}

	// 在周期的中点（反拍）重置开火权，防止一个判定窗口内双连发
	float ResetPoint = TapTime * 0.5f;
	if (OldTapTime < ResetPoint && CurrentTapTime >= ResetPoint)
	{
		bHasFiredThisBeat = false;
	}

	// 自动射击模式逻辑：长按开火且本拍未射击且处于卡点窗口内
	if (bIsAutoFireMode && bIsFireInputHeld && !bHasFiredThisBeat)
	{
		// 当处于卡点窗口内（例如拍子刚开始或接近结束时）
		if (CurrentTapTime <= 0.05f || CurrentTapTime >= TapTime - 0.05f)
		{
			bHasFiredThisBeat = true;
			ExecuteFire();
			// 注意：自动模式不增加也不扣除耐力
		}
	}

	// 体力消耗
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
		CurrentSP += SPRegenRate * DeltaTime;
		if (CurrentSP >= MaxSP)
		{
			CurrentSP = MaxSP;
		}
	}

	// Broadcast SP update
	if (GetWorld() && GetWorld()->GetGameInstance())
	{
		if (UDelegatesSubsystem* DelegatesSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
		{
			DelegatesSubsystem->CurrentSPDelegate.Broadcast(GetSPPercent());
		}
	}

	// Check for nearby enemies (3 meters = 300 units)
	bool bEnemyNearby = false;
	
	TArray<AActor*> FoundEnemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyCharacter::StaticClass(), FoundEnemies);
	
	for (AActor* EnemyActor : FoundEnemies)
	{
		if (EnemyActor) 
		{
			float Distance = GetDistanceTo(EnemyActor);
			if (Distance <= 300.0f)
			{
				bEnemyNearby = true;
				break;
			}
		}
	}

	if (AHeroController* PC = Cast<AHeroController>(GetController()))
	{
		PC->SetWarningUI(bEnemyNearby);
	}
}

void AHero::Fire()
{
	bIsFireInputHeld = true;

	// 如果是自动模式，长按逻辑由 Tick 处理，此处不需要执行单发判定
	if (bIsAutoFireMode) return;

	if (bHasFiredThisBeat) return;

	// 只要在判定窗口内（Early 或 Late），点下确认开火
	// Late window: [0, DelayTime]
	// Early window: [TapTime - DelayTime, TapTime]
	
	if (CurrentTapTime <= DelayTime) // Late hit - fire now
	{
		bHasFiredThisBeat = true;
		SequentialShotCount++;
		GetWorldTimerManager().SetTimer(ResetShotCountTimer, this, &AHero::ResetShotCount, ShotCountResetTime, false);
		
		// 卡点射击增加耐力
		CurrentSP = FMath::Clamp(CurrentSP + 10.0f, 0.0f, MaxSP);
		
		ExecuteFire();
	}
	else if (CurrentTapTime >= TapTime - DelayTime) // Early hit - wait until beat
	{
		bHasFiredThisBeat = true;
		SequentialShotCount++;
		GetWorldTimerManager().SetTimer(ResetShotCountTimer, this, &AHero::ResetShotCount, ShotCountResetTime, false);
		
		// 卡点射击增加耐力
		CurrentSP = FMath::Clamp(CurrentSP + 10.0f, 0.0f, MaxSP);
		
		float TimeToBeat = TapTime - CurrentTapTime;
		// 如果时间太短，直接开火，否则延迟开火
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
		// MISS: 节奏不对
		UE_LOG(LogTemp, Log, TEXT("MISS! Incorrect Rhythm. CurrentTime: %f"), CurrentTapTime);
		
		// 未卡点射击扣除耐力
		CurrentSP = FMath::Clamp(CurrentSP - 10.0f, 0.0f, MaxSP);
		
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
	UE_LOG(LogTemp, Warning, TEXT("Fire Mode Switched: %s"), bIsAutoFireMode ? TEXT("AUTO") : TEXT("MANUAL"));
}

void AHero::ChangebMask()
{
	bMask = !bMask;
	// 调用蓝图事件接口
	OnMaskStateChanged(bMask);
	//UE_LOG(LogTemp, Warning, TEXT("ChangebMask called! New bMask value: %s"), bMask ? TEXT("True") : TEXT("False"));
}

void AHero::SetMaxSpeed(float NewSpeed)
{
	GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
}

void AHero::StartSprint()
{
	if (CurrentSP > MaxSP / 2.0f)
	{
		bIsSprinting = true;
		SetMaxSpeed(600.0f);
	}
}

void AHero::StopSprint()
{
	bIsSprinting = false;
	SetMaxSpeed(300.0f);
}

void AHero::ExecuteFire()
{
	if (CurrentWeapon)
	{
		CurrentWeapon->Fire(PlayerAttack, GetDamageMultiplier(), BalanceConstant);
		
		// 触发蓝图事件接口用于闪白
		OnFireFlashTriggered();

		// 同时发送全局子系统广播
		if (GetWorld() && GetWorld()->GetGameInstance())
		{
			if (UDelegatesSubsystem* DS = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
			{
				DS->OnFireFlashDelegate.Broadcast();
			}
		}
	}
}

void AHero::ResetShotCount()
{
	SequentialShotCount = 0;
	UE_LOG(LogTemp, Log, TEXT("Shot Count Reset"));
}

float AHero::GetDamageMultiplier() const
{
	if (SequentialShotCount >= 40) return 2.0f;
	if (SequentialShotCount >= 20) return 1.4f;
	if (SequentialShotCount >= 10) return 1.2f;
	if (SequentialShotCount >= 5)  return 1.1f;
	return 1.0f;
}

void AHero::HandleHealthChanged(float CurrentHealth)
{
	if (UDelegatesSubsystem* DelegatesSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
	{
		// Assuming MaxHealth is 100 or getting it from component for percentage
		float MaxHP = 100.0f; 
		if (HealthComponent) MaxHP = HealthComponent->GetMaxHealth();
		
		DelegatesSubsystem->CurrentHealthDelegate.Broadcast(CurrentHealth / MaxHP);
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
	// Play death effects from base class (but we don't want to Destroy yet if we want to wait)
	// Actually, let's just do what CharacterBase does but delay the UI.
	
	// If we call Super::Death(), it calls Destroy().
	// Let's copy the effects from base class but skip Destroy() for now, or just let it Destroy and use the Controller's timer.

	AHeroController* PC = Cast<AHeroController>(GetController());
	
	// Play sounds/particles (copied logic from base or just call a modified Super)
	// Since I shouldn't change CharacterBase, I'll just override and handle it here.

	if (DeathParticle)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DeathParticle, GetActorLocation(), GetActorRotation(), FVector(1.0f / 9.0f));
	}
	if (DeathSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
	}

	if (PC)
	{
		FTimerHandle TimerHandle;
		GetWorldTimerManager().SetTimer(TimerHandle, PC, &AHeroController::ShowSettlementUI, 1.0f, false);
	}

	// Disable input and movement instead of immediate Destroy
	DetachFromControllerPendingDestroy();
	GetCharacterMovement()->DisableMovement();
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	// We can destroy the actor after a longer delay if needed, or just leave it.
	SetLifeSpan(1.5f); 
}

float AHero::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	
	if (ActualDamage > 0.0f)
	{
		if (AHeroController* PC = Cast<AHeroController>(GetController()))
		{
			PC->ShowHurtUI();
		}
	}
	
	return ActualDamage;
}
