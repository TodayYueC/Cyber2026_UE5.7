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

AHero::AHero()
{
	CurrentFireDamage = FireDamage;
	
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
	if (UDelegatesSubsystem* DelegatesSubsystem = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
	{
		DelegatesSubsystem->CurrentSPDelegate.Broadcast(GetSPPercent());
	}
}

void AHero::Fire()
{
	if (bHasFiredThisBeat) return;

	// 只要在判定窗口内（Early 或 Late），点下瞬发开火
	if (CurrentTapTime >= TapTime - DelayTime || CurrentTapTime <= DelayTime)
	{
		bHasFiredThisBeat = true; // 消耗本轮节拍开火权
		ExecuteFire(); // 瞬间开枪
	}
	else
	{
		// MISS: 节奏不对
		UE_LOG(LogTemp, Log, TEXT("MISS! Incorrect Rhythm. CurrentTime: %f"), CurrentTapTime);
		// 这里可以添加哑火音效或视觉提示
	}
}

void AHero::ChangebMask()
{
	bMask = !bMask;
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
		CurrentWeapon->Fire(CurrentFireDamage);
	}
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



