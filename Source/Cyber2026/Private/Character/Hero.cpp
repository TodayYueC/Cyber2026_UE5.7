// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Hero.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AHero::AHero()
{
	PrimaryActorTick.bCanEverTick = true;
	//摄像机与弹簧臂
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	SpringArm->SetupAttachment(RootComponent);
	Camera->SetupAttachment(SpringArm);
	// 设置摄像机位置
	Camera->SetRelativeLocation(FVector::ZeroVector);
	SpringArm->TargetArmLength = 180.0f;
	SpringArm->SocketOffset = FVector(0.0f, 65.0f, 60.0f);
	
	// 旋转逻辑
	SpringArm->bUsePawnControlRotation = false;
	Camera->bUsePawnControlRotation = false;
	// 禁用角色自身随控制器旋转（Yaw, Pitch, Roll），让角色独立于视角朝向
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	// 朝向移动方向
	GetCharacterMovement()->bOrientRotationToMovement = true;
	
	// 调整骨骼网格体的相对旋转和位置，使其与胶囊体对齐
	GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));

	// 设置角色旋转速率
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
}

void AHero::BeginPlay()
{
	Super::BeginPlay();
}

void AHero::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}
