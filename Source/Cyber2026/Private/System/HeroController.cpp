// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "System/HeroController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"

#include "Character/Hero.h"
#include "Subsystem/DelegatesSubsystem.h"

namespace HeroControllerConstants
{
	constexpr float InitialCameraPitch = -20.0f;
}

void AHeroController::BeginPlay()
{
	Super::BeginPlay();

	// 设置初始摄像机俯仰角
	FRotator InitialRotation = GetControlRotation();
	InitialRotation.Pitch = HeroControllerConstants::InitialCameraPitch;
	SetControlRotation(InitialRotation);

	// 添加输入映射上下文
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = 
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (InputMappingContext)
		{
			Subsystem->AddMappingContext(InputMappingContext, 0);
		}
	}

	// 初始化主菜单UI
	if (MainMenuWidgetClass)
	{
		MainMenuWidget = CreateWidget<UUserWidget>(this, MainMenuWidgetClass);
		if (MainMenuWidget)
		{
			MainMenuWidget->AddToViewport();
			
			// 配置为菜单模式
			bIsGamePaused = true;
			SetPause(true);
			bShowMouseCursor = true;
			
			FInputModeUIOnly InputMode;
			InputMode.SetWidgetToFocus(MainMenuWidget->TakeWidget());
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			SetInputMode(InputMode);
		}
	}
}

void AHeroController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	// 绑定增强输入动作
	if (MoveAction)
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHeroController::HandleMove);
	}
	
	if (LookAction)
	{
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHeroController::HandleLook);
	}
	
	if (FireAction)
	{
		EnhancedInput->BindAction(FireAction, ETriggerEvent::Started, this, &AHeroController::HandleFireStarted);
		EnhancedInput->BindAction(FireAction, ETriggerEvent::Completed, this, &AHeroController::HandleFireCompleted);
	}
	
	if (ChangeMaskAction)
	{
		EnhancedInput->BindAction(ChangeMaskAction, ETriggerEvent::Started, this, &AHeroController::HandleChangeMask);
	}
	
	if (SprintAction)
	{
		EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AHeroController::HandleSprintStarted);
		EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHeroController::HandleSprintCompleted);
	}
	
	if (PauseAction)
	{
		PauseAction->bTriggerWhenPaused = true;
		EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &AHeroController::HandleTogglePause);
	}

	// 绑定调试按键
	InputComponent->BindKey(EKeys::H, IE_Pressed, this, &AHeroController::HandleDebugHeal);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &AHeroController::HandleToggleFireMode);
}

void AHeroController::HandleMove(const FInputActionValue& Value)
{
	if (!GetCharacter())
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	
	// 获取控制器的Yaw旋转
	const FRotator YawRotation(0.0f, GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	// 添加移动输入
	GetCharacter()->AddMovementInput(ForwardDirection, MovementVector.Y);
	GetCharacter()->AddMovementInput(RightDirection, MovementVector.X);
}

void AHeroController::HandleLook(const FInputActionValue& Value)
{
	if (!GetCharacter())
	{
		return;
	}

	const FVector2D LookVector = Value.Get<FVector2D>();
	AddYawInput(LookVector.X);
	AddPitchInput(LookVector.Y);
}

void AHeroController::HandleFireStarted()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->Fire();
	}
}

void AHeroController::HandleFireCompleted()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->StopFire();
	}
}

void AHeroController::HandleChangeMask()
{
	AHero* Hero = GetPawn<AHero>();
	if (!Hero)
	{
		return;
	}

	Hero->ChangeMaskState();
	
	// 广播面具状态变化
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
		{
			DS->VisibleChangeDelegate.Broadcast(Hero->GetMaskState());
		}
	}
}

void AHeroController::HandleSprintStarted()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->StartSprint();
	}
}

void AHeroController::HandleSprintCompleted()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->StopSprint();
	}
}

void AHeroController::StartGame()
{
	// 移除主菜单
	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
	}

	// 创建战斗HUD
	if (FightHudClass && !FightHudWidget)
	{
		FightHudWidget = CreateWidget<UUserWidget>(this, FightHudClass);
		if (FightHudWidget)
		{
			FightHudWidget->AddToViewport();
		}
	}

	// 切换到游戏模式
	SetPause(false);
	bShowMouseCursor = false;
	SetInputModeGame();
}

void AHeroController::HandleTogglePause()
{
	// 如果主菜单显示中，不处理暂停
	if (MainMenuWidget && MainMenuWidget->IsInViewport())
	{
		return;
	}

	bIsGamePaused = !bIsGamePaused;
	SetPause(bIsGamePaused);

	if (bIsGamePaused)
	{
		// 创建或显示暂停菜单
		if (PauseWidgetClass && !PauseWidget)
		{
			PauseWidget = CreateWidget<UUserWidget>(this, PauseWidgetClass);
		}

		if (PauseWidget)
		{
			PauseWidget->AddToViewport();
			SetInputModeUI(PauseWidget);
		}
	}
	else
	{
		// 隐藏暂停菜单
		if (PauseWidget)
		{
			PauseWidget->RemoveFromParent();
		}

		bShowMouseCursor = false;
		SetInputModeGame();
	}
}

void AHeroController::ShowSettlementUI()
{
	// 移除战斗HUD
	if (FightHudWidget)
	{
		FightHudWidget->RemoveFromParent();
	}

	// 创建结算UI
	if (SettlementWidgetClass && !SettlementWidget)
	{
		SettlementWidget = CreateWidget<UUserWidget>(this, SettlementWidgetClass);
	}

	if (SettlementWidget)
	{
		SettlementWidget->AddToViewport();
		SetInputModeUI(SettlementWidget);
	}
}

void AHeroController::ShowHurtUI()
{
	if (!HurtWidgetClass)
	{
		return;
	}

	// 每次受伤创建新的Widget（用于播放动画后自动销毁）
	if (UUserWidget* HurtWidget = CreateWidget<UUserWidget>(this, HurtWidgetClass))
	{
		HurtWidget->AddToViewport();
	}
}

void AHeroController::SetWarningUI(bool bShow)
{
	if (bShow)
	{
		// 显示警告UI
		if (!WarningWidget && WarningWidgetClass)
		{
			WarningWidget = CreateWidget<UUserWidget>(this, WarningWidgetClass);
		}
		
		if (WarningWidget && !WarningWidget->IsInViewport())
		{
			WarningWidget->AddToViewport();
		}
	}
	else
	{
		// 隐藏警告UI
		if (WarningWidget && WarningWidget->IsInViewport())
		{
			WarningWidget->RemoveFromParent();
		}
	}
}

void AHeroController::HandleDebugHeal()
{
	if (AHero* Hero = GetPawn<AHero>())
	{
		Hero->HealToFull();
	}
}

void AHeroController::HandleToggleFireMode()
{
	if (AHero* Hero = GetPawn<AHero>())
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

