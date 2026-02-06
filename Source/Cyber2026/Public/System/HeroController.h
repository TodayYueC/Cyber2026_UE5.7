// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"

#include "HeroController.generated.h"

class UInputAction;
class UInputMappingContext;
class UUserWidget;

/**
 * 
 */
UCLASS()
class CYBER2026_API AHeroController : public APlayerController
{
	GENERATED_BODY()
public:
	// 输入映射上下文，用于定义按键映射
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputMappingContext* HeroIMC;
	// 移动输入动作
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* HeroMove;
	// 视角输入动作
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* HeroLook;
	// 开火输入动作
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* HeroFire;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* HeroChange;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* HeroRun;
	
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* HeroPause;
	
	// UI Classes
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> MainWidgetClass;
	
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> PauseWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> FightHudClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> SettlementWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> HurtWidgetClass;

	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> WarningWidgetClass;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Fire();
	void StopFire();
	void Change();
	void Run();
	void StopRun();
	void TogglePause();
	
	void ToggleFireMode();

	/** 调试功能：回满血 */
	void DebugHeal();

	void SetInputModeGame();
	void SetInputModeUI(UUserWidget* Widget);

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	void StartGame();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowSettlementUI();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void ShowHurtUI();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetWarningUI(bool bShow);

	// UFUNCTION(BlueprintCallable, Category = "Game")
	// void RestartLevel();
	//
	// UFUNCTION(BlueprintCallable, Category = "Game")
	// void QuitGame();

private:
	UPROPERTY()
	UUserWidget* MainWidgetInstance;

	UPROPERTY()
	UUserWidget* PauseWidgetInstance;

	UPROPERTY()
	UUserWidget* FightHudInstance;

	UPROPERTY()
	UUserWidget* SettlementWidgetInstance;

	UPROPERTY()
	UUserWidget* WarningWidgetInstance;

	bool bIsPaused;
};
