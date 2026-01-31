// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DelegatesSubsystem.generated.h"

DECLARE_DYNAMIC_DELEGATE_OneParam(FHealthDelegate,float,Health);

/**
 * 
 */
UCLASS()
class CYBER2026_API UDelegatesSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	FHealthDelegate CurrentHealthDelegate;
	
};
