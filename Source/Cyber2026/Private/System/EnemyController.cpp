// Copyright 2026 Cyber2026 Project. All Rights Reserved.

#include "System/EnemyController.h"

AEnemyController::AEnemyController()
{
}

void AEnemyController::BeginPlay()
{
	Super::BeginPlay();
}

void AEnemyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	// TODO: 在此处启动行为树
	// if (BehaviorTreeAsset)
	// {
	//     RunBehaviorTree(BehaviorTreeAsset);
	// }
}

