// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "UI/TimeWidget.h"

#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"

void UTimeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 如果计时器已暂停，不更新
	if (bIsTimerPaused)
	{
		return;
	}

	// 检查玩家角色是否存活
	const ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	if (!IsValid(PlayerCharacter))
	{
		// 如果计时已开始且角色无效，暂停计时（角色死亡）
		if (TotalElapsedTime > 0.0f)
		{
			bIsTimerPaused = true;
		}
		return;
	}

	// 更新计时
	TotalElapsedTime += InDeltaTime;

	// 更新文本显示
	if (TimeText)
	{
		TimeText->SetText(FText::FromString(GetFormattedTime()));
	}
}

int32 UTimeWidget::GetMinutes() const
{
	return FMath::FloorToInt(TotalElapsedTime / 60.0f);
}

int32 UTimeWidget::GetSeconds() const
{
	return FMath::FloorToInt(TotalElapsedTime) % 60;
}

FString UTimeWidget::GetFormattedTime() const
{
	return FString::Printf(TEXT("%02d:%02d"), GetMinutes(), GetSeconds());
}
