// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DelegatesSubsystem.generated.h"

DECLARE_DYNAMIC_DELEGATE_OneParam(FHealthDelegate,float,Health);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVisibleChangeDelegate,bool,bVisible);
DECLARE_DYNAMIC_DELEGATE_OneParam(FSPDelegate,float,SP);
/**
 * 
 */
UCLASS()
class CYBER2026_API UDelegatesSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
public:
	
	FHealthDelegate CurrentHealthDelegate;
	
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FVisibleChangeDelegate VisibleChangeDelegate;
};
