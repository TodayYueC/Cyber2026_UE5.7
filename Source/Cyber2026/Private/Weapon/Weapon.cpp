// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon/Weapon.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Character/EnemyCharacter.h"
#include "NiagaraFunctionLibrary.h"

// Sets default values
AWeapon::AWeapon()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
	RootComponent = WeaponMesh;
}

// Called when the game starts or when spawned
void AWeapon::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWeapon::Fire(float PlayerAttack, float Multiplier, float BalanceConstant)
{
	// 1. 调试
	GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("Weapon Fired!"));
	
	// 2. 播放枪口特效 (假设 Socket 名称为 MuzzleFlashSocket)
	 if (MuzzleFlash)
	 {
	 	UNiagaraFunctionLibrary::SpawnSystemAttached(MuzzleFlash, WeaponMesh, TEXT("MuzzleFlashSocket"), FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
	 }

	// 3. 从屏幕中心进行射线检测
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		FVector CameraLoc;
		FRotator CameraRot;
		PC->GetPlayerViewPoint(CameraLoc, CameraRot);

		FVector TraceStart = CameraLoc;
		FVector TraceEnd = TraceStart + (CameraRot.Vector() * Range);

		FHitResult HitResult;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		Params.AddIgnoredActor(GetOwner());

		bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, Params);

		// 4. 绘制调试线
		DrawDebugLine(GetWorld(), TraceStart, TraceEnd, bHit ? FColor::Green : FColor::Red, false, 1.0f, 0, 0.15f);

		if (bHit)
		{
			AActor* HitActor = HitResult.GetActor();
			AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(HitActor);

			if (Enemy)
			{
				// 5. 播放击中音效
				if (HitSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, HitSound, HitResult.Location);
				}

				// 6. 播放击中位置特效
				if (ImpactEffect)
				{
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ImpactEffect, HitResult.Location, HitResult.ImpactNormal.Rotation());
				}

				// 7. 造成伤害
				float EnemyDefense = Enemy->EnemyDefense;
				float BaseDamage = (PlayerAttack - EnemyDefense) * BalanceConstant;
				if (BaseDamage < 0.f) BaseDamage = 0.f;

				float RandomFactor = FMath::FRandRange(0.9f, 1.1f);
				float FinalDamage = BaseDamage * Multiplier * RandomFactor;

				UGameplayStatics::ApplyDamage(HitActor, FinalDamage, PC, this, nullptr);
			}
			else
			{
				// 8. 播放未击中音效 (击中了非怪物物体)
				if (MissSound)
				{
					UGameplayStatics::PlaySoundAtLocation(this, MissSound, HitResult.Location);
				}
			}
		}
		else
		{
			// 8. 播放未击中音效 (完全没击中任何东西)
			if (MissSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, MissSound, TraceEnd);
			}
		}
	}
}
