// Fill out your copyright notice in the Description page of Project Settings.


#include "System/HeroController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "Character/Hero.h"
#include "Subsystem/DelegatesSubsystem.h"

void AHeroController::BeginPlay()
{
	Super::BeginPlay();
	// 获取当前的控制旋转
	FRotator InitialRotation = GetControlRotation();
	// 设置初始俯仰角（Pitch）为 -20 度，调整初始视角高度
	InitialRotation.Pitch = -20.0f;
	SetControlRotation(InitialRotation);

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (HeroIMC)
		{
			Subsystem->AddMappingContext(HeroIMC, 0);
		}
	}
}

void AHeroController::SetupInputComponent()
{
	Super::SetupInputComponent();
	// 增强输入
	if (UEnhancedInputComponent* EI = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (HeroMove)
		{
			EI->BindAction(HeroMove, ETriggerEvent::Triggered, this, &AHeroController::Move);
		}
		if (HeroLook)
		{
			EI->BindAction(HeroLook, ETriggerEvent::Triggered, this, &AHeroController::Look);
		}
		if (HeroFire)
		{
			EI->BindAction(HeroFire, ETriggerEvent::Started, this, &AHeroController::Fire);
		}
		if (HeroChange)
		{
			EI->BindAction(HeroChange, ETriggerEvent::Started, this, &AHeroController::Change);
		}
		if (HeroRun)
		{
			EI->BindAction(HeroRun, ETriggerEvent::Started, this, &AHeroController::Run);
			EI->BindAction(HeroRun, ETriggerEvent::Completed, this, &AHeroController::StopRun);
		}
	}
}

void AHeroController::Move(const FInputActionValue& Value)
{

	FVector2D MovementVector = Value.Get<FVector2D>();
	if (GetCharacter())
	{
		// 获取当前控制器的旋转
		FRotator InitialRotation = GetControlRotation();
		FRotator YawRotation(0.0f, InitialRotation.Yaw, 0.0f);
		FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		// 添加前后移动输入
		GetCharacter()->AddMovementInput(ForwardDirection, MovementVector.Y);
		GetCharacter()->AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AHeroController::Look(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (GetCharacter())
	{
		AddYawInput(MovementVector.X);
		AddPitchInput(MovementVector.Y);
	}
}

void AHeroController::Fire()
{
	GetPawn<AHero>()->Fire();
}

void AHeroController::Change()
{
	
	GetPawn<AHero>()->ChangebMask();
	GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>()->VisibleChangeDelegate.Broadcast(GetPawn<AHero>()->GetMask());
}

void AHeroController::Run()
{
	GetPawn<AHero>()->StartSprint();
}

void AHeroController::StopRun()
{
	GetPawn<AHero>()->StopSprint();
}
