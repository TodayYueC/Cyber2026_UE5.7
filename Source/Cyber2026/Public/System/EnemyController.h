// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyController.generated.h"

/**
 * AEnemyController - 敌人AI控制器
 * 
 * 控制敌人的AI行为，包括寻路、攻击决策等。
 * 可以在此类中配置行为树和黑板。
 */
UCLASS()
class CYBER2026_API AEnemyController : public AAIController
{
	GENERATED_BODY()

public:
	AEnemyController();

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
};
