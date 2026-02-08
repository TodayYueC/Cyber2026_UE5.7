// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FightHud.generated.h"

class UProgressBar;

/**
 * UFightHud - 战斗界面HUD
 * 
 * 显示玩家的生命值和体力值进度条。
 * 通过订阅DelegatesSubsystem的事件自动更新。
 */
UCLASS()
class CYBER2026_API UFightHud : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// ==================== UI绑定 ====================
	
	/** 生命值进度条 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	/** 体力值进度条 */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> SPBar;

private:
	/** 更新生命值进度条 */
	UFUNCTION()
	void OnHealthPercentChanged(float HealthPercent);

	/** 更新体力值进度条 */
	UFUNCTION()
	void OnSPPercentChanged(float SPPercent);
};
