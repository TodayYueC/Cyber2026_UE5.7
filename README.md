# Cyber2026 - 技术文档

<div align="center">

![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.7-blue?style=for-the-badge&logo=unrealengine)
![C++](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus)


**基于 Unreal Engine 5.7 的节奏射击游戏引擎实现**

*事件驱动架构 · 组件化设计*

</div>

---

## 📋 目录

- [技术栈概览](#技术栈概览)
- [架构设计](#架构设计)
- [核心技术实现](#核心技术实现)
- [设计模式应用](#设计模式应用)
- [性能优化策略](#性能优化策略)
- [代码规范与质量](#代码规范与质量)
- [模块依赖分析](#模块依赖分析)
- [构建与部署](#构建与部署)

---

## 技术栈概览

| 层级 | 技术选型                 | 说明                          |
|------|----------------------|-----------------------------|
| **引擎** | Unreal Engine 5.7    | 最新稳定版，支持 Nanite/Lumen       |
| **语言** | C++17                | 现代 C++ 特性（constexpr, 结构化绑定） |
| **输入系统** | Enhanced Input System | UE5 新一代输入框架，支持上下文切换         |
| **UI框架** | UMG                  | 混合使用，支持数据绑定                 |
| **AI系统** | 行为树                  | 控制敌人行为                      |
| **渲染增强** | DLSS 4               | 提升帧率插件使用                    |

---

## 架构设计

### 分层架构

项目采用严格的**五层分层架构**，确保各层职责清晰、依赖单向：

```
┌─────────────────────────────────────────────────────────────────────────┐
│                              架构分层图                                   │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                         │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │ 第1层: 表现层 (Presentation Layer)                               │  │
│   │ ┌───────────────┐ ┌───────────────┐ ┌───────────────┐           │  │
│   │ │  UFightHud    │ │ UTimeWidget   │ │ UPauseWidget  │           │  │
│   │ │  ProgressBar  │ │ TextBlock     │ │ Button        │           │  │
│   │ └───────┬───────┘ └───────┬───────┘ └───────────────┘           │  │
│   │         │ 订阅              │                                     │  │
│   └─────────┼─────────────────┼─────────────────────────────────────┘  │
│             │                  │                                        │
│             ▼                  ▼                                        │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │ 第2层: 事件总线层 (Event Bus Layer)                              │  │
│   │ ┌───────────────────────────────────────────────────────────┐   │  │
│   │ │              UDelegatesSubsystem                          │   │  │
│   │ │  ┌─────────────────┐ ┌─────────────────┐                  │   │  │
│   │ │  │HealthDelegate   │ │ SPDelegate      │                  │   │  │
│   │ │  │(float Percent)  │ │(float Percent)  │                  │   │  │
│   │ │  └─────────────────┘ └─────────────────┘                  │   │  │
│   │ │  ┌─────────────────┐ ┌─────────────────┐                  │   │  │
│   │ │  │MaskDelegate     │ │FireFlashDelegate│                  │   │  │
│   │ │  │(bool State)     │ │(void)           │                  │   │  │
│   │ │  └─────────────────┘ └─────────────────┘                  │   │  │
│   │ └───────────────────────────────────────────────────────────┘   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              ▲                                          │
│                              │ 广播                                      │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │ 第3层: 业务逻辑层 (Business Logic Layer)                         │  │
│   │ ┌───────────────────────────────────────────────────────────┐   │  │
│   │ │                    AHero                                  │   │  │
│   │ │  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐          │   │  │
│   │ │  │RhythmSystem │ │StaminaSystem│ │ ComboSystem │          │   │  │
│   │ │  │BeatDuration │ │CurrentSP    │ │ ShotCount   │          │   │  │
│   │ │  │BeatTolerance│ │RegenRate    │ │ Multiplier  │          │   │  │
│   │ │  └─────────────┘ └─────────────┘ └─────────────┘          │   │  │
│   │ └───────────────────────────────────────────────────────────┘   │  │
│   │ ┌───────────────────────────────────────────────────────────┐   │  │
│   │ │               AEnemyCharacter                             │   │  │
│   │ │  ┌─────────────┐ ┌─────────────┐                          │   │  │
│   │ │  │ Visibility  │ │ ChainDeath  │                          │   │  │
│   │ │  │ System      │ │ System      │                          │   │  │
│   │ │  └─────────────┘ └─────────────┘                          │   │  │
│   │ └───────────────────────────────────────────────────────────┘   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              ▲                                          │
│                              │ 组合                                      │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │ 第4层: 组件层 (Component Layer)                                  │  │
│   │ ┌───────────────────────────────────────────────────────────┐   │  │
│   │ │              UHealthComponent                             │   │  │
│   │ │  - MaxHealth, CurrentHealth                               │   │  │
│   │ │  - TakeDamage(float) -> float                             │   │  │
│   │ │  - Heal(float) -> float                                   │   │  │
│   │ │  - OnHealthChanged (Local Delegate)                       │   │  │
│   │ └───────────────────────────────────────────────────────────┘   │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                              ▲                                          │
│                              │ 继承                                      │
│   ┌─────────────────────────────────────────────────────────────────┐  │
│   │ 第5层: 基础设施层 (Infrastructure Layer)                         │  │
│   │ ┌─────────────────────┐ ┌─────────────────────┐                 │  │
│   │ │  ACharacterBase     │ │   AWeapon           │                 │  │
│   │ │  (Abstract)         │ │   LineTrace         │                 │  │
│   │ │  +TakeDamage()      │ │   DamageCalculation │                 │  │
│   │ │  +Death()           │ │   VFX/SFX           │                 │  │
│   │ └─────────────────────┘ └─────────────────────┘                 │  │
│   └─────────────────────────────────────────────────────────────────┘  │
│                                                                         │
└─────────────────────────────────────────────────────────────────────────┘
```

### 依赖规则

```
表现层 ──────▶ 事件总线层 ──────▶ 业务逻辑层 ──────▶ 组件层 ──────▶ 基础设施层
   │               │                  │                │               │
   ▼               ▼                  ▼                ▼               ▼
只订阅事件      只转发广播         核心逻辑          可复用组件      UE基类封装
不引用游戏对象   无业务逻辑        状态管理          无依赖          稳定接口
```

**设计决策**：
-  UI层**只能**订阅事件总线，**禁止**直接引用游戏对象
-  事件总线**只做转发**，不包含业务逻辑
-  组件层**无外部依赖**，可独立测试
-  基础设施层封装UE接口，隔离引擎变化

---

## 核心技术实现

### 1. 节奏射击判定系统 (Rhythm Shooting System)

#### 技术难点
在射击游戏中实现音游级别的节拍判定，需要解决：
- 时间精度问题（毫秒级判定）
- Early Hit 的延迟开火实现
- 防止同一节拍重复触发

#### 实现方案

```cpp
// Hero.h - 节奏系统核心数据结构
class AHero : public ACharacterBase
{
protected:
    // 节拍周期配置（可在编辑器调节）
    UPROPERTY(EditDefaultsOnly, Category = "Rhythm", meta = (ClampMin = "0.1"))
    float BeatDuration = 1.0f;      // 一个节拍周期（秒）
    
    UPROPERTY(EditDefaultsOnly, Category = "Rhythm", meta = (ClampMin = "0.01"))
    float BeatTolerance = 0.25f;    // 判定窗口容差（秒）
    
    float CurrentBeatTime = 0.0f;   // 当前节拍时间（循环 0 → BeatDuration）

private:
    uint8 bHasFiredThisBeat : 1;    // 防重复触发标志（位域优化）
    FTimerHandle FireTimerHandle;    // Early Hit 延迟开火计时器
};
```

#### 判定算法流程图

```
                        ┌─────────────────┐
                        │   Fire() 调用    │
                        └────────┬────────┘
                                 │
                        ┌────────▼────────┐
                        │ 检查自动模式?    │
                        │ bIsAutoFireMode │
                        └────────┬────────┘
                                 │
                    ┌────────────┴────────────┐
                    │ true                    │ false
                    ▼                         ▼
            ┌───────────────┐        ┌───────────────────┐
            │ 由 Tick 处理   │        │ 检查本拍是否已射击  │
            │ 自动卡点逻辑   │        │ bHasFiredThisBeat │
            └───────────────┘        └─────────┬─────────┘
                                               │
                                      ┌────────┴────────┐
                                      │ true            │ false
                                      ▼                 ▼
                              ┌─────────────┐   ┌─────────────────┐
                              │   返回      │   │ 计算判定窗口     │
                              │ (防重复)    │   └────────┬────────┘
                              └─────────────┘            │
                                                         │
                    ┌────────────────────────────────────┼────────────────────────────────────┐
                    │                                    │                                    │
         CurrentBeatTime <= Tolerance         Tolerance < CurrentBeatTime         CurrentBeatTime >= Duration - Tolerance
                    │                          < Duration - Tolerance                        │
                    ▼                                    │                                    ▼
            ┌───────────────┐                           ▼                            ┌───────────────┐
            │   LATE HIT    │                   ┌───────────────┐                    │  EARLY HIT    │
            │ 立即 Execute  │                   │     MISS      │                    │ 计算延迟时间   │
            │ Fire()        │                   │ 扣除体力 -10  │                    │ = Duration -  │
            │ 恢复体力 +10  │                   │ 重置连击      │                    │   CurrentTime │
            └───────────────┘                   └───────────────┘                    └───────┬───────┘
                                                                                             │
                                                                                    ┌────────▼────────┐
                                                                                    │ 延迟 > 0.01s?   │
                                                                                    └────────┬────────┘
                                                                                             │
                                                                              ┌──────────────┴──────────────┐
                                                                              │ true                        │ false
                                                                              ▼                             ▼
                                                                      ┌───────────────┐            ┌───────────────┐
                                                                      │ SetTimer      │            │ 立即 Execute  │
                                                                      │ 延迟到节拍点   │            │ Fire()        │
                                                                      │ 再 Execute    │            └───────────────┘
                                                                      └───────────────┘
```

#### 核心代码实现

```cpp
// Hero.cpp - 射击判定核心逻辑
void AHero::Fire()
{
    bIsFireInputHeld = true;

    // Guard Clause: 自动模式由 Tick 处理
    if (bIsAutoFireMode) return;
    
    // Guard Clause: 防止同一节拍重复射击
    if (bHasFiredThisBeat) return;

    // 判定窗口计算
    const bool bIsLateHit = CurrentBeatTime <= BeatTolerance;
    const bool bIsEarlyHit = CurrentBeatTime >= BeatDuration - BeatTolerance;

    if (bIsLateHit)
    {
        // Late Hit: 立即开火
        bHasFiredThisBeat = true;
        SequentialShotCount++;
        GetWorldTimerManager().SetTimer(
            ComboResetTimerHandle, this, &AHero::ResetShotCount, ComboResetTime, false);
        
        CurrentSP = FMath::Clamp(CurrentSP + OnBeatSPGain, 0.0f, MaxSP);
        ExecuteFire();
    }
    else if (bIsEarlyHit)
    {
        // Early Hit: 延迟到节拍点开火
        bHasFiredThisBeat = true;
        SequentialShotCount++;
        GetWorldTimerManager().SetTimer(
            ComboResetTimerHandle, this, &AHero::ResetShotCount, ComboResetTime, false);
        
        CurrentSP = FMath::Clamp(CurrentSP + OnBeatSPGain, 0.0f, MaxSP);

        const float TimeToBeat = BeatDuration - CurrentBeatTime;
        if (TimeToBeat <= 0.01f)
        {
            ExecuteFire();  // 时间太短，直接开火
        }
        else
        {
            // 设置定时器，延迟到节拍点
            GetWorldTimerManager().SetTimer(
                FireTimerHandle, this, &AHero::ExecuteFire, TimeToBeat, false);
        }
    }
    else
    {
        // MISS: 惩罚
        UE_LOG(LogTemp, Log, TEXT("MISS! CurrentBeatTime: %f"), CurrentBeatTime);
        CurrentSP = FMath::Clamp(CurrentSP - OffBeatSPCost, 0.0f, MaxSP);
        ResetShotCount();
    }
}
```

---

### 2. 三层委托事件架构 (Three-Layer Delegate Architecture)

#### 架构设计目标
- **完全解耦**：UI 层不引用任何游戏对象
- **数据转换集中**：绝对值→百分比转换只在一处
- **生命周期安全**：防止悬空指针调用

#### 数据流向图

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                           三层委托数据流                                      │
└─────────────────────────────────────────────────────────────────────────────┘

第1层: 组件本地委托 (Component Local Delegate)
┌───────────────────────────────────────────────────────────────┐
│ UHealthComponent                                              │
│                                                               │
│ TakeDamage(50.0f)                                            │
│     │                                                         │
│     ├─► CurrentHealth = 75.0f                                │
│     │                                                         │
│     └─► OnHealthChanged.Broadcast(75.0f)  ◄─── 广播绝对值     │
│                         │                                     │
└─────────────────────────┼─────────────────────────────────────┘
                          │
                          │ AddDynamic (订阅)
                          ▼
第2层: 角色中继层 (Character Relay Layer)
┌───────────────────────────────────────────────────────────────┐
│ AHero::HandleHealthChanged(float CurrentHealth)              │
│                                                               │
│     // 数据转换：绝对值 → 百分比                               │
│     float MaxHP = HealthComponent->GetMaxHealth(); // 100.0  │
│     float Percent = CurrentHealth / MaxHP;         // 0.75   │
│                                                               │
│     // 转发到全局子系统                                        │
│     UDelegatesSubsystem* DS = GetSubsystem<...>();           │
│     DS->CurrentHealthDelegate.Broadcast(Percent); ◄─ 广播百分比│
│                         │                                     │
└─────────────────────────┼─────────────────────────────────────┘
                          │
                          │ Broadcast (广播)
                          ▼
第3层: 全局事件总线 (Global Event Bus)
┌───────────────────────────────────────────────────────────────┐
│ UDelegatesSubsystem : public UGameInstanceSubsystem          │
│                                                               │
│     UPROPERTY(BlueprintAssignable)                           │
│     FOnHealthPercentChanged CurrentHealthDelegate;           │
│                         │                                     │
│                         ├─────────────────┐                  │
│                         │                 │                  │
└─────────────────────────┼─────────────────┼──────────────────┘
                          │                 │
                          ▼                 ▼
              ┌───────────────────┐ ┌───────────────────┐
              │ UFightHud         │ │ 其他订阅者...      │
              │ SetPercent(0.75)  │ │                   │
              │ 显示 75%          │ │                   │
              └───────────────────┘ └───────────────────┘
```

#### 生命周期管理（防止悬空指针）

```cpp
// FightHud.cpp - 订阅与取消订阅

void UFightHud::NativeConstruct()
{
    Super::NativeConstruct();

    // 安全获取子系统
    if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
    {
        if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
        {
            // 订阅委托
            DS->CurrentHealthDelegate.AddDynamic(this, &UFightHud::OnHealthPercentChanged);
            DS->CurrentSPDelegate.AddDynamic(this, &UFightHud::OnSPPercentChanged);
        }
    }
}

void UFightHud::NativeDestruct()
{
    // ️ 销毁前必须取消订阅，防止悬空指针
    if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
    {
        if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
        {
            DS->CurrentHealthDelegate.RemoveDynamic(this, &UFightHud::OnHealthPercentChanged);
            DS->CurrentSPDelegate.RemoveDynamic(this, &UFightHud::OnSPPercentChanged);
        }
    }

    Super::NativeDestruct();
}
```

---

### 3. 死亡连锁系统与递归防护 (Chain Death & Recursion Guard)

#### 技术难点
敌人死亡时对周围造成AOE伤害，如果不加防护会导致：
```
敌人A死亡 → 伤害敌人B → 敌人B死亡 → 伤害敌人A → 敌人A再次死亡 → 无限递归 → 栈溢出崩溃
```

#### 解决方案：提前设置死亡标志

```cpp
// EnemyCharacter.cpp - 死亡连锁实现

void AEnemyCharacter::Death()
{
    // Guard Clause: 防止重复调用
    if (IsDead() || IsPendingKillPending())
    {
        return;
    }

    // 关键步骤1: 立即设置死亡标志
    // 这会使得连锁伤害回到本敌人时，TakeDamage() 检查 bIsDead 并直接返回
    bIsDead = true;

    // 关键步骤2: 执行连锁伤害（此时 Actor 还未销毁）
    TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
    ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

    TArray<AActor*> IgnoreActors;
    IgnoreActors.Add(this);  // 忽略自身

    TArray<AActor*> OverlappedActors;

    const bool bHasOverlap = UKismetSystemLibrary::SphereOverlapActors(
        GetWorld(),
        GetActorLocation(),
        EnemyConstants::ChainDeathRadius,  // 100.0f (1米)
        ObjectTypes,
        AEnemyCharacter::StaticClass(),     // 只检测敌人
        IgnoreActors,
        OverlappedActors
    );

    if (bHasOverlap)
    {
        for (AActor* OverlappedActor : OverlappedActors)
        {
            if (IsValid(OverlappedActor))
            {
                UGameplayStatics::ApplyDamage(
                    OverlappedActor,
                    EnemyConstants::ChainDeathDamage,  // 50.0f
                    GetController(),
                    this,
                    UDamageType::StaticClass()
                );
            }
        }
    }

    // 关键步骤3: 播放特效和销毁
    if (DeathParticle)
    {
        constexpr float ParticleScale = 1.0f / 9.0f;
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), DeathParticle, GetActorLocation(), 
            GetActorRotation(), FVector(ParticleScale));
    }

    if (DeathSound)
    {
        UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation());
    }

    Destroy();
}
```

#### 递归防护流程

```
敌人A::Death() 调用
│
├─► bIsDead = true  ◄─────────────── 第1步：立即设置标志
│
├─► SphereOverlapActors()  ◄──────── 第2步：检测周围敌人
│       │
│       └─► 发现敌人B
│           │
│           └─► ApplyDamage(敌人B, 50)
│                   │
│                   └─► 敌人B::TakeDamage()
│                           │
│                           ├─► 检查 bIsDead: false ✓
│                           │
│                           ├─► 扣除血量，血量归零
│                           │
│                           └─► 敌人B::Death()
│                                   │
│                                   ├─► bIsDead = true
│                                   │
│                                   └─► 连锁伤害敌人A
│                                           │
│                                           └─► 敌人A::TakeDamage()
│                                                   │
│                                                   └─► 检查 bIsDead: true ✓
│                                                       │
│                                                       └─► return 0  ◄── 递归终止！
│
├─► 播放特效  ◄─────────────────────── 第3步：视觉反馈
│
└─► Destroy()  ◄────────────────────── 第4步：销毁 Actor
```

---

### 4. 组件化生命值系统 (Component-Based Health System)

#### 设计目标
- **可复用**：所有角色类型共享同一组件
- **可测试**：组件无外部依赖，可独立单元测试
- **可扩展**：支持伤害、治疗、事件广播

#### 类设计

```cpp
// HealthComponent.h - 完整接口

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CYBER2026_API UHealthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHealthComponent();

    // ==================== 事件委托 ====================
    
    /** 生命值变化时广播 */
    UPROPERTY(BlueprintAssignable, Category = "Health|Events")
    FOnHealthChangedDelegate OnHealthChanged;

    // ==================== 查询接口（const, 无副作用）====================
    
    UFUNCTION(BlueprintPure, Category = "Health")
    FORCEINLINE float GetCurrentHealth() const { return CurrentHealth; }

    UFUNCTION(BlueprintPure, Category = "Health")
    FORCEINLINE float GetMaxHealth() const { return MaxHealth; }

    UFUNCTION(BlueprintPure, Category = "Health")
    FORCEINLINE float GetHealthPercent() const 
    { 
        return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f; 
    }

    UFUNCTION(BlueprintPure, Category = "Health")
    FORCEINLINE bool IsAlive() const { return CurrentHealth > 0.0f; }

    // ==================== 修改接口（有返回值，便于链式处理）====================
    
    /** 设置血量，返回实际设置的值 */
    UFUNCTION(BlueprintCallable, Category = "Health")
    void SetCurrentHealth(float NewHealth);

    /** 造成伤害，返回实际伤害值 */
    UFUNCTION(BlueprintCallable, Category = "Health")
    float TakeDamage(float DamageAmount);

    /** 恢复生命，返回实际治疗值 */
    UFUNCTION(BlueprintCallable, Category = "Health")
    float Heal(float HealAmount);

protected:
    virtual void BeginPlay() override;

    /** 最大生命值（编辑器可配置） */
    UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
    float MaxHealth = 100.0f;

private:
    /** 当前生命值（运行时状态） */
    float CurrentHealth;
};
```

---

### 5. 武器射线检测与伤害计算 (Weapon Raycast & Damage Calculation)

#### 伤害公式

```
FinalDamage = (PlayerAttack - EnemyDefense) × BalanceConstant × Multiplier × RandomFactor

其中：
├── PlayerAttack     : 玩家基础攻击力 (配置, 默认 25)
├── EnemyDefense     : 敌人防御力 (敌人属性, 默认 5)
├── BalanceConstant  : 全局平衡常数 (配置, 默认 1.0)
├── Multiplier       : 连击伤害倍率 (1.0 ~ 2.0)
└── RandomFactor     : 随机浮动 (0.9 ~ 1.1)
```

#### 射线检测实现

```cpp
// Weapon.cpp

bool AWeapon::PerformLineTrace(FHitResult& OutHitResult) const
{
    const APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC) return false;

    // 从摄像机中心发射射线（准星位置）
    FVector CameraLoc;
    FRotator CameraRot;
    PC->GetPlayerViewPoint(CameraLoc, CameraRot);

    const FVector TraceStart = CameraLoc;
    const FVector TraceEnd = TraceStart + (CameraRot.Vector() * Range);

    // 配置碰撞查询
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);           // 忽略武器自身
    Params.AddIgnoredActor(GetOwner());     // 忽略持有者

    const bool bHit = GetWorld()->LineTraceSingleByChannel(
        OutHitResult, 
        TraceStart, 
        TraceEnd, 
        ECC_Visibility,  // 使用可见性通道
        Params
    );

#if ENABLE_DRAW_DEBUG
    DrawDebugLine(
        GetWorld(), 
        TraceStart, 
        TraceEnd, 
        bHit ? FColor::Green : FColor::Red, 
        false, 
        WeaponConstants::DebugLineLifetime
    );
#endif

    return bHit;
}
```

---

## 设计模式应用

### 模式清单

| 模式 | 应用位置 | 具体实现 |
|------|---------|---------|
| **组件模式 (Component)** | UHealthComponent | 可复用的生命值管理，挂载到任意 Actor |
| **观察者模式 (Observer)** | 委托系统 | OnHealthChanged, CurrentHealthDelegate |
| **发布-订阅模式 (Pub-Sub)** | DelegatesSubsystem | 全局事件总线，多对多通信 |
| **中继模式 (Relay)** | Hero::HandleHealthChanged | 组件事件 → 数据转换 → 全局广播 |
| **模板方法模式 (Template Method)** | CharacterBase::Death() | 基类定义流程，子类重写细节 |
| **Guard Clause 模式** | 所有方法入口 | 提前返回，减少嵌套 |
| **常量对象模式 (Constant Object)** | namespace HeroConstants | 集中管理魔法数字 |

### SOLID 原则应用

| 原则 | 应用 |
|------|------|
| **S** 单一职责 | HealthComponent 只管血量<br>Hero 只管玩家逻辑<br>DelegatesSubsystem 只做事件转发 |
| **O** 开闭原则 | 添加新 UI 无需修改 Hero 代码<br>添加新敌人类型继承 EnemyCharacter |
| **L** 里氏替换 | AHero/AEnemyCharacter 可替换 ACharacterBase 使用 |
| **I** 接口隔离 | UI 只订阅需要的委托<br>组件只暴露必要接口 |
| **D** 依赖倒置 | UI 依赖抽象(委托)，不依赖具体(Hero) |

---

## 性能优化策略

### 1. Tick 优化

```cpp
// CharacterBase.cpp - 基类默认关闭 Tick
ACharacterBase::ACharacterBase()
{
    PrimaryActorTick.bCanEverTick = false;  // 基类不需要 Tick
}

// Hero.cpp - 需要时才开启
AHero::AHero()
{
    PrimaryActorTick.bCanEverTick = true;   // Hero 需要更新节奏系统
}
```

**性能影响**：
```
假设 60 FPS, 100 个敌人:
├── 全部开启 Tick: 100 × 60 = 6000 次/秒
└── 按需开启:      1 × 60 = 60 次/秒 (只有 Hero)

性能提升: 99%
```

### 2. 位域布尔值优化

```cpp
// Hero.h - 使用位域
private:
    uint8 bIsSprinting : 1;
    uint8 bIsAutoFireMode : 1;
    uint8 bIsFireInputHeld : 1;
    uint8 bHasFiredThisBeat : 1;
    // 4 个布尔值共享 1 字节，节省 75% 内存
```

### 3. 常量表达式优化

```cpp
// Hero.cpp - 编译时计算
namespace HeroConstants
{
    constexpr float DefaultWalkSpeed = 300.0f;
    constexpr float SprintSpeed = 600.0f;
    constexpr float AutoFireWindowTolerance = 0.05f;
    constexpr float EnemyProximityWarningDistance = 300.0f;
}
// 使用时无运行时开销
```

### 4. 智能指针安全

```cpp
// 使用 TObjectPtr 替代裸指针
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
TObjectPtr<USpringArmComponent> SpringArm;  // 而非 USpringArmComponent*

// 优势:
//  编辑器模式下空指针访问会有警告
//  更高效的垃圾回收追踪
//  未来引擎版本的兼容性
```


---
## 模块依赖分析

### Build.cs 配置

```csharp
public class Cyber2026 : ModuleRules
{
    public Cyber2026(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core",           // UE 核心
            "CoreUObject",    // UObject 系统
            "Engine",         // 引擎功能
            "InputCore",      // 输入基础
            "EnhancedInput",  // UE5 增强输入
            "AIModule",       // AI 模块
            "UMG",            // UI 框架
            "Niagara"         // 粒子系统
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "Slate",          // UI 底层
            "SlateCore"       // UI 核心
        });
    }
}
```

---

## 构建与部署

### 开发环境

| 组件            | 版本     |
|---------------|--------|
| Unreal Engine | 5.7    |
| Rider         | 2025.3 |



---

## 文档索引

| 文档 | 描述 |
|------|------|
| [ARCHITECTURE.md](Source/Cyber2026/ARCHITECTURE.md) | 架构设计文档 |
| [DELEGATE_DECOUPLING.md](Source/Cyber2026/DELEGATE_DECOUPLING.md) | 委托系统详解 |


---

## 版本信息

| 项目 | 信息 |
|------|------|
| 项目名称 | Cyber2026 |
| 引擎版本 | Unreal Engine 5.7 |
| 目标平台 | Windows 64-bit |


---

<div align="center">

**Cyber2026 技术文档**

**YueC**

*事件驱动架构 · 组件化设计 · 高性能优化*

</div>

