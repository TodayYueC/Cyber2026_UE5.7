// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "HeroController.generated.h"

class UInputAction;
class UInputMappingContext;
class UUserWidget;

/**
 * AHeroController - 玩家控制器
 * 
 * 处理玩家输入、UI管理和游戏状态控制。
 * 
 * 主要职责：
 * - 处理增强输入系统的输入绑定
 * - 管理游戏UI（主菜单、暂停、战斗HUD、结算等）
 * - 控制游戏暂停状态
 */
UCLASS()
class CYBER2026_API AHeroController : public APlayerController
{
	GENERATED_BODY()

public:
	// ==================== 游戏控制接口 ====================
	
	/** 开始游戏（从主菜单进入） */
	UFUNCTION(BlueprintCallable, Category = "Game")
	void StartGame();

	/** 显示结算UI */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowSettlementUI();

	/** 显示受伤UI效果 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowHurtUI();

	/** 设置敌人接近警告UI的显示状态 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetWarningUI(bool bShow);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	// ==================== 输入配置 ====================
	
	/** 输入映射上下文 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

	/** 移动输入动作 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** 视角输入动作 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	/** 开火输入动作 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> FireAction;

	/** 切换面具输入动作 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ChangeMaskAction;

	/** 冲刺输入动作 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	/** 暂停输入动作 */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> PauseAction;

	// ==================== UI配置 ====================
	
	/** 主菜单Widget类 */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	/** 暂停菜单Widget类 */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> PauseWidgetClass;

	/** 战斗HUD Widget类 */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> FightHudClass;

	/** 结算Widget类 */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> SettlementWidgetClass;

	/** 受伤效果Widget类 */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> HurtWidgetClass;

	/** 敌人接近警告Widget类 */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> WarningWidgetClass;

private:
	// ==================== 输入处理 ====================
	
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleFireStarted();
	void HandleFireCompleted();
	void HandleChangeMask();
	void HandleSprintStarted();
	void HandleSprintCompleted();
	void HandleTogglePause();
	void HandleToggleFireMode();
	void HandleDebugHeal();

	// ==================== UI管理 ====================
	
	void SetInputModeGame();
	void SetInputModeUI(UUserWidget* Widget);

	// ==================== UI实例 ====================
	
	UPROPERTY()
	TObjectPtr<UUserWidget> MainMenuWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> PauseWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> FightHudWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> SettlementWidget;

	UPROPERTY()
	TObjectPtr<UUserWidget> WarningWidget;

	/** 游戏是否处于暂停状态 */
	uint8 bIsGamePaused : 1;
};
