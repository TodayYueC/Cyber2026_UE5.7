// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimeWidget.generated.h"

class UTextBlock;

/**
 * UTimeWidget - 游戏计时器Widget
 * 
 * 显示游戏已进行的时间，格式为 "MM:SS"。
 * 当玩家角色死亡时自动暂停计时。
 */
UCLASS()
class CYBER2026_API UTimeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	//~ Begin UUserWidget Interface
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	//~ End UUserWidget Interface

	// ==================== 时间访问接口 ====================
	
	/** 获取已过去的分钟数 */
	UFUNCTION(BlueprintPure, Category = "Timer")
	int32 GetMinutes() const;

	/** 获取已过去的秒数（不含分钟部分） */
	UFUNCTION(BlueprintPure, Category = "Timer")
	int32 GetSeconds() const;

	/** 获取格式化的时间字符串 "MM:SS" */
	UFUNCTION(BlueprintPure, Category = "Timer")
	FString GetFormattedTime() const;

	/** 获取总计时时间（秒） */
	UFUNCTION(BlueprintPure, Category = "Timer")
	FORCEINLINE float GetTotalElapsedTime() const { return TotalElapsedTime; }

	/** 暂停计时器 */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void PauseTimer() { bIsTimerPaused = true; }

	/** 恢复计时器 */
	UFUNCTION(BlueprintCallable, Category = "Timer")
	void ResumeTimer() { bIsTimerPaused = false; }

	/** 检查计时器是否暂停 */
	UFUNCTION(BlueprintPure, Category = "Timer")
	FORCEINLINE bool IsTimerPaused() const { return bIsTimerPaused; }

protected:
	// ==================== UI绑定 ====================
	
	/** 时间显示文本 */
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget), Category = "Timer")
	TObjectPtr<UTextBlock> TimeText;

private:
	/** 总计时时间（秒） */
	float TotalElapsedTime = 0.0f;

	/** 计时器是否暂停 */
	uint8 bIsTimerPaused : 1;
};
