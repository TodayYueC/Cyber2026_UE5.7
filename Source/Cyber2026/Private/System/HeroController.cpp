// Fill out your copyright notice in the Description page of Project Settings.


#include "System/HeroController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "GameFramework/Character.h"
#include "Character/Hero.h"
#include "Subsystem/DelegatesSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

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

	// Initialize Main UI
	if (MainWidgetClass)
	{
		MainWidgetInstance = CreateWidget<UUserWidget>(this, MainWidgetClass);
		if (MainWidgetInstance)
		{
			MainWidgetInstance->AddToViewport();
			
			// Setup for Start Menu
			bIsPaused = true;
			SetPause(true);
			bShowMouseCursor = true;
			FInputModeUIOnly InputMode;
			InputMode.SetWidgetToFocus(MainWidgetInstance->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			SetInputMode(InputMode);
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
			EI->BindAction(HeroFire, ETriggerEvent::Completed, this, &AHeroController::StopFire);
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
		if (HeroPause)
		{
			HeroPause->bTriggerWhenPaused = true;
			EI->BindAction(HeroPause, ETriggerEvent::Started, this, &AHeroController::TogglePause);
		}
	}
	
	// 绑定调试按键 H 用于回血
	InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AHeroController::DebugHeal);
	// 绑定按键 B 用于切换射击模式
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &AHeroController::ToggleFireMode);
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
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->Fire();
	}
}

void AHeroController::StopFire()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->StopFire();
	}
}

void AHeroController::Change()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->ChangebMask();
		if (UDelegatesSubsystem* DS = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->VisibleChangeDelegate.Broadcast(Hero->GetMask());
		}
	}
}

void AHeroController::Run()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->StartSprint();
	}
}

void AHeroController::StopRun()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->StopSprint();
	}
}

void AHeroController::StartGame()
{
	if (MainWidgetInstance)
	{
		MainWidgetInstance->RemoveFromParent();
	}

	if (FightHudClass && !FightHudInstance)
	{
		FightHudInstance = CreateWidget<UUserWidget>(this, FightHudClass);
		if (FightHudInstance)
		{
			FightHudInstance->AddToViewport();
		}
	}

	SetPause(false);
	bShowMouseCursor = false;
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void AHeroController::TogglePause()
{
	if (MainWidgetInstance && MainWidgetInstance->IsInViewport()) return;

	bIsPaused = !bIsPaused;
	SetPause(bIsPaused);

	if (bIsPaused)
	{
		if (PauseWidgetClass && !PauseWidgetInstance)
		{
			PauseWidgetInstance = CreateWidget<UUserWidget>(this, PauseWidgetClass);
		}

		if (PauseWidgetInstance)
		{
			PauseWidgetInstance->AddToViewport();
		}

		bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		if (PauseWidgetInstance)
		{
			InputMode.SetWidgetToFocus(PauseWidgetInstance->TakeWidget());
		}
		SetInputMode(InputMode);
	}
	else
	{
		if (PauseWidgetInstance)
		{
			PauseWidgetInstance->RemoveFromParent();
		}

		bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		SetInputMode(InputMode);
	}
}

void AHeroController::ShowSettlementUI()
{
	if (FightHudInstance)
	{
		FightHudInstance->RemoveFromParent();
	}

	if (SettlementWidgetClass && !SettlementWidgetInstance)
	{
		SettlementWidgetInstance = CreateWidget<UUserWidget>(this, SettlementWidgetClass);
	}

	if (SettlementWidgetInstance)
	{
		SettlementWidgetInstance->AddToViewport();
		bShowMouseCursor = true;
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(SettlementWidgetInstance->TakeWidget());
		SetInputMode(InputMode);
	}
}

void AHeroController::ShowHurtUI()
{
	if (HurtWidgetClass)
	{
		UUserWidget* HurtWidget = CreateWidget<UUserWidget>(this, HurtWidgetClass);
		if (HurtWidget)
		{
			HurtWidget->AddToViewport();
		}
	}
}

void AHeroController::SetWarningUI(bool bShow)
{
	if (bShow)
	{
		if (!WarningWidgetInstance && WarningWidgetClass)
		{
			WarningWidgetInstance = CreateWidget<UUserWidget>(this, WarningWidgetClass);
			if (WarningWidgetInstance)
			{
				WarningWidgetInstance->AddToViewport();
			}
		}
		else if (WarningWidgetInstance && !WarningWidgetInstance->IsInViewport())
		{
			WarningWidgetInstance->AddToViewport();
		}
	}
	else
	{
		if (WarningWidgetInstance && WarningWidgetInstance->IsInViewport())
		{
			WarningWidgetInstance->RemoveFromParent();
		}
	}
}

void AHeroController::DebugHeal()
{
	if (AHero* Hero = Cast<AHero>(GetPawn()))
	{
		Hero->HealToFull();
	}
}

void AHeroController::ToggleFireMode()
{
	if (AHero* Hero = Cast<AHero>(GetPawn()))
	{
		Hero->ToggleFireMode();
	}
}

void AHeroController::SetInputModeGame()
{
	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
}

void AHeroController::SetInputModeUI(UUserWidget* Widget)
{
	bShowMouseCursor = true;
	FInputModeUIOnly InputMode;
	if (Widget)
	{
		InputMode.SetWidgetToFocus(Widget->TakeWidget());
	}
	SetInputMode(InputMode);
}

// void AHeroController::RestartLevel()
// {
// 	if (GetWorld())
// 	{
// 		UGameplayStatics::OpenLevel(GetWorld(), FName(*GetWorld()->GetName()), false);
// 	}
// }
//
// void AHeroController::QuitGame()
// {
// 	if (GetWorld())
// 	{
// 		GetWorld()->GetFirstPlayerController()->ConsoleCommand("quit");
// 	}
// }
