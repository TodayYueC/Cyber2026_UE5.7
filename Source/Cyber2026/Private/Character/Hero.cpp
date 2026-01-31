// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Hero.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Weapon/Weapon.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"

AHero::AHero()
{
	CurrentFireDamage = FireDamage;
	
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
	CurrentTapTime = 0.0f;
	
	bMask = true;
}

void AHero::BeginPlay()
{
	Super::BeginPlay();
	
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
	CurrentTapTime += DeltaTime;
	
	if (CurrentTapTime >= TapTime)
	{
		CurrentTapTime = 0.0f;
	}
}

void AHero::Fire()
{
	if (CurrentTapTime >= TapTime - DelayTime)
	{
		float WaitTime = TapTime - CurrentTapTime;
		if (WaitTime > 0.0f)
		{
			if (!GetWorldTimerManager().IsTimerActive(FireTimerHandle))
			{
				GetWorldTimerManager().SetTimer(FireTimerHandle, this, &AHero::ExecuteFire, WaitTime, false);
			}
		}
		else
		{
			GetWorldTimerManager().ClearTimer(FireTimerHandle);
			ExecuteFire();
		}
	}
}

void AHero::ChangebMask()
{
	bMask = !bMask;
	//UE_LOG(LogTemp, Warning, TEXT("ChangebMask called! New bMask value: %s"), bMask ? TEXT("True") : TEXT("False"));
}

void AHero::ExecuteFire()
{
	if (CurrentWeapon)
	{
		CurrentWeapon->Fire(CurrentFireDamage);
	}
	CurrentTapTime = 0.0f;
}
