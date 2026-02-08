# Cyber2026 完整委托解耦关系详解

## 目录

1. [委托系统总览](#委托系统总览)
2. [生命值委托链](#生命值委托链)
3. [体力值委托链](#体力值委托链)
4. [面具系统委托链](#面具系统委托链)
5. [开火闪光委托链](#开火闪光委托链)
6. [完整流程图](#完整流程图)
7. [解耦层次分析](#解耦层次分析)
8. [所有委托代码映射表](#所有委托代码映射表)

---

## 委托系统总览

### 系统架构图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                         委托系统三层架构                                   │
└─────────────────────────────────────────────────────────────────────────┘

第1层：数据源层（Component/Character）
├─ UHealthComponent          # 生命值管理
├─ AHero                     # 体力值管理
└─ AHeroController           # 输入和状态管理

第2层：中继转发层（Character/Controller）
├─ AHero::HandleHealthChanged()      # 接收组件事件 → 转发到全局
├─ AHero::BroadcastSPUpdate()        # 本地计算 → 转发到全局
├─ AHero::ExecuteFire()              # 触发事件 → 转发到全局
└─ AHeroController::HandleChangeMask()# 输入处理 → 转发到全局

第3层：全局广播层（Subsystem）
└─ UDelegatesSubsystem
   ├─ CurrentHealthDelegate    # 生命值百分比
   ├─ CurrentSPDelegate        # 体力值百分比
   ├─ VisibleChangeDelegate    # 面具状态变化
   └─ OnFireFlashDelegate      # 开火闪光效果

第4层：观察者层（UI/Gameplay）
├─ UFightHud                  # 战斗HUD
├─ AEnemyCharacter            # 敌人角色
└─ 其他订阅者...
```

---

## 生命值委托链

### 完整流程图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        生命值委托完整流程                                   │
└─────────────────────────────────────────────────────────────────────────┘

触发源：受到伤害
┌──────────────────────────────────────────────────────────────────────┐
│ 文件: CharacterBase.cpp:44                                            │
│ 方法: ACharacterBase::TakeDamage()                                   │
│ 代码: HealthComponent->TakeDamage(ActualDamage);                     │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第1层】数据源层 - HealthComponent                                     │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: HealthComponent.cpp:31-48                                      │
│ 方法: UHealthComponent::TakeDamage()                                 │
│                                                                      │
│ float UHealthComponent::TakeDamage(float DamageAmount)               │
│ {                                                                    │
│     const float OldHealth = CurrentHealth;                           │
│     CurrentHealth = FMath::Max(CurrentHealth - DamageAmount, 0.0f);  │
│     const float ActualDamage = OldHealth - CurrentHealth;            │
│                                                                      │
│     if (ActualDamage > 0.0f)                                         │
│     {                                                                │
│         OnHealthChanged.Broadcast(CurrentHealth); // ← 广播绝对值      │
│         //                        ↑                                  │
│         //                  比如: 75.0                               │
│     }                                                                │
│     return ActualDamage;                                             │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             │ 委托: OnHealthChanged(75.0)
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第2层】中继转发层 - Hero                                              │
├──────────────────────────────────────────────────────────────────────┤
│ 订阅位置: Hero.cpp:93-96 (BeginPlay)                                 │
│ HealthComponent->OnHealthChanged.AddDynamic(                         │
│     this, &AHero::HandleHealthChanged                                │
│ );                                                                   │
├──────────────────────────────────────────────────────────────────────┤
│ 回调方法: Hero.cpp:362-371                                           │
│                                                                      │
│ void AHero::HandleHealthChanged(float CurrentHealth)                 │
│ {                                                                    │
│     if (UGameInstance* GI = GetWorld()->GetGameInstance())           │
│     {                                                                │
│         if (UDelegatesSubsystem* DS = GI->GetSubsystem<...>())       │
│         {                                                            │
│             const float MaxHP = HealthComponent->GetMaxHealth();     │
│                                                                      │
│             // 关键转换：绝对值 → 百分比                               │
│             float HealthPercent = CurrentHealth / MaxHP;             │
│             //    ↑                                                  │
│             // 75.0 / 100.0 = 0.75                                   │
│                                                                      │
│             // 广播到全局子系统                                        │
│             DS->CurrentHealthDelegate.Broadcast(HealthPercent);      │
│             //                                  ↑                    │
│             //                            比如: 0.75                 │
│         }                                                            │
│     }                                                                │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             │ 全局委托: CurrentHealthDelegate(0.75)
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第3层】全局广播层 - DelegatesSubsystem                                │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: DelegatesSubsystem.h:44-46                                     │
│                                                                      │
│ UCLASS()                                                             │
│ class UDelegatesSubsystem : public UGameInstanceSubsystem            │
│ {                                                                    │
│     UPROPERTY(BlueprintAssignable)                                   │
│     FOnHealthPercentChanged CurrentHealthDelegate;                   │
│     // ↑                                                             │
│     // 这是全局委托，任何地方都能订阅                                   │
│ };                                                                   │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             │ 所有订阅者都会收到通知
                             │
              ┌──────────────┴──────────────┐
              │                             │
              ▼                             ▼
┌─────────────────────────┐   ┌─────────────────────────┐
│ 【第4层】观察者层 - UI  │   │   其他潜在订阅者...      │
├─────────────────────────┤   └─────────────────────────┘
│ 文件: FightHud.cpp      │
│                         │
│ ┌─────────────────────┐ │
│ │ NativeConstruct()   │ │
│ │ (订阅位置: 第17行)   │ │
│ └─────────────────────┘ │
│ DS->CurrentHealthDelegate.AddDynamic(                                │
│     this, &UFightHud::OnHealthPercentChanged                         │
│ );                                                                   │
│                         │
│ ┌─────────────────────┐ │
│ │ 回调方法: 第38-43行  │ │
│ └─────────────────────┘ │
│ void UFightHud::OnHealthPercentChanged(float HealthPercent)          │
│ {                                                                    │
│     if (HealthBar)                                                   │
│     {                                                                │
│         HealthBar->SetPercent(HealthPercent);                        │
│         //                    ↑                                      │
│         //              设置为 0.75                                  │
│         //              血条显示 75%                                  │
│     }                                                                │
│ }                                                                    │
└──────────────────────────────────────────────────────────────────────┘
```

### 数据转换详解

| 层次 | 数据类型 | 示例值 | 说明 |
|------|---------|--------|------|
| **第1层** HealthComponent | 绝对值 | `75.0` | 当前生命值 |
| **第2层** Hero 转换 | 计算 | `75.0 / 100.0` | 除以最大生命值 |
| **第3层** 全局广播 | 百分比 | `0.75` | 标准化的 0.0-1.0 值 |
| **第4层** UI 显示 | 进度条 | `75%` | SetPercent(0.75) |

### 解耦优势


 不使用全局子系统：
```cpp
UFightHud::NativeConstruct()
{
    // 问题1: 需要找到 Hero
    AHero* Hero = Cast<AHero>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
    
    // 问题2: 需要访问 HealthComponent
    if (Hero && Hero->HealthComponent)
    {
        // 问题3: 需要自己计算百分比
        Hero->HealthComponent->OnHealthChanged.AddDynamic(this, &UFightHud::OnHealthChanged);
    }
}

void UFightHud::OnHealthChanged(float CurrentHealth)
{
    // 问题4: 每个UI都要重复这个计算
    float MaxHealth = GetHeroMaxHealth(); // 怎么获取？
    float Percent = CurrentHealth / MaxHealth;
    HealthBar->SetPercent(Percent);
}

依赖关系：
UFightHud → AHero → UHealthComponent
(强耦合)
(松耦合，只依赖接口)
```

 使用全局子系统：
```cpp
UFightHud::NativeConstruct()
{
    // 优点1: 不需要知道 Hero 在哪里
    UDelegatesSubsystem* DS = GetGameInstance()->GetSubsystem<UDelegatesSubsystem>();
    
    // 优点2: 订阅全局事件，简单清晰
    DS->CurrentHealthDelegate.AddDynamic(this, &UFightHud::OnHealthPercentChanged);
}

void UFightHud::OnHealthPercentChanged(float HealthPercent)
{
    // 优点3: 百分比已经计算好了，直接使用
    HealthBar->SetPercent(HealthPercent);
}

依赖关系：
UFightHud → UDelegatesSubsystem
(松耦合，只依赖接口)
```

---

## 体力值委托链

### 完整流程图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        体力值委托完整流程                                   │
└─────────────────────────────────────────────────────────────────────────┘

触发源：每帧更新
┌──────────────────────────────────────────────────────────────────────┐
│ 文件: Hero.cpp:115-174                                               │
│ 方法: AHero::Tick()                                                  │
│ 代码: UpdateStamina(DeltaTime);                                      │
│       BroadcastSPUpdate();                                           │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第1层】数据源层 - Hero                                               │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: Hero.cpp:286-301                                               │
│ 方法: AHero::UpdateStamina()                                         │
│                                                                      │
│ void AHero::UpdateStamina(float DeltaTime)                           │
│ {                                                                    │
│     if (bIsSprinting)                                                │
│     {                                                                │
│         // 冲刺消耗体力                                               │
│         CurrentSP -= SprintConsumptionRate * DeltaTime;              │
│         if (CurrentSP <= 0.0f)                                       │
│         {                                                            │
│             CurrentSP = 0.0f;                                        │
│             StopSprint();                                            │
│         }                                                            │
│     }                                                                │
│     else                                                             │
│     {                                                                │
│         // 自然恢复                                                   │
│         CurrentSP = FMath::Min(CurrentSP + SPRegenRate * DeltaTime,  │
│                                MaxSP);                               │
│         //          ↑                                                │
│         //    比如更新后: CurrentSP = 80.0                            │
│     }                                                                │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第2层】中继转发层 - Hero                                              │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: Hero.cpp:303-312                                               │
│ 方法: AHero::BroadcastSPUpdate()                                     │
│                                                                      │
│ void AHero::BroadcastSPUpdate()                                      │
│ {                                                                    │
│     if (UGameInstance* GI = GetWorld()->GetGameInstance())           │
│     {                                                                │
│         if (UDelegatesSubsystem* DS = GI->GetSubsystem<...>())       │
│         {                                                            │
│             // 计算百分比                                             │
│             float SPPercent = GetSPPercent();                        │
│             //                ↑                                      │
│             //    = CurrentSP / MaxSP                                │
│             //    = 80.0 / 100.0 = 0.8                               │
│                                                                      │
│             // 广播到全局                                             │
│             DS->CurrentSPDelegate.Broadcast(SPPercent);              │
│             //                              ↑                        │
│             //                          广播 0.8                      │
│         }                                                            │
│     }                                                                │
│ }                                                                    │
│                                                                      │
│ float AHero::GetSPPercent() const                                    │
│ {                                                                    │
│     return MaxSP > 0.0f ? CurrentSP / MaxSP : 0.0f;                  │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             │ 全局委托: CurrentSPDelegate(0.8)
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第3层】全局广播层 - DelegatesSubsystem                                │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: DelegatesSubsystem.h:53-55                                     │
│                                                                      │
│ UPROPERTY(BlueprintAssignable)                                       │
│ FOnSPPercentChanged CurrentSPDelegate;                               │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第4层】观察者层 - UI                                                  │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: FightHud.cpp:18 (订阅)                                         │
│ DS->CurrentSPDelegate.AddDynamic(this, &UFightHud::OnSPPercentChanged);│
│                                                                      │
│ 文件: FightHud.cpp:46-51 (回调)                                      │
│ void UFightHud::OnSPPercentChanged(float SPPercent)                  │
│ {                                                                    │
│     if (SPBar)                                                       │
│     {                                                                │
│         SPBar->SetPercent(SPPercent); // 设置为 0.8，显示 80%         │
│     }                                                                │
│ }                                                                    │
└──────────────────────────────────────────────────────────────────────┘
```

### 关键区别：为什么体力没有独立组件？

| 系统 | 组件化 | 原因 |
|------|--------|------|
| **生命值** |  独立组件 `UHealthComponent` | 所有角色（玩家+敌人）都需要生命值，可复用 |
| **体力值** |  直接在 `AHero` 中 | 只有玩家角色需要体力值，不需要复用 |

```cpp
生命值：通用功能 → 组件化
├─ AHero 有 HealthComponent
├─ AEnemyCharacter 有 HealthComponent
└─ 未来的 ANPCCharacter 也可以有

体力值：玩家专属 → 内嵌在类中
└─ 只有 AHero 有 SP 系统
```

---

## 面具系统委托链

### 完整流程图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        面具系统委托完整流程                                 │
└─────────────────────────────────────────────────────────────────────────┘

触发源：玩家按下切换面具键（比如 E 键）
┌──────────────────────────────────────────────────────────────────────┐
│ 文件: HeroController.cpp:103                                         │
│ 输入绑定: ChangeMaskAction → HandleChangeMask()                      │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第1层】输入处理层 - HeroController                                    │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: HeroController.cpp:164-180                                     │
│ 方法: AHeroController::HandleChangeMask()                            │
│                                                                      │
│ void AHeroController::HandleChangeMask()                             │
│ {                                                                    │
│     AHero* Hero = GetPawn<AHero>();                                  │
│     if (!Hero) return;                                               │
│                                                                      │
│     // 步骤1: 修改 Hero 的本地状态                                     │
│     Hero->ChangeMaskState();                                         │
│     //    ↓                                                          │
│     // bMaskActive 从 true 切换到 false（或相反）                      │
│                                                                      │
│     // 步骤2: 广播到全局子系统                                          │
│     if (UGameInstance* GI = GetWorld()->GetGameInstance())           │
│     {                                                                │
│         if (UDelegatesSubsystem* DS = GI->GetSubsystem<...>())       │
│         {                                                            │
│             DS->VisibleChangeDelegate.Broadcast(Hero->GetMaskState());│
│             //                                  ↑                    │
│             //                            比如: false                │
│             //                       (切换到蓝色面具)                  │
│         }                                                            │
│     }                                                                │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第2层】本地状态更新 - Hero                                            │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: Hero.cpp:244-248                                               │
│ 方法: AHero::ChangeMaskState()                                       │
│                                                                      │
│ void AHero::ChangeMaskState()                                        │
│ {                                                                    │
│     bMaskActive = !bMaskActive; // true → false                      │
│     OnMaskStateChanged(bMaskActive); // 蓝图事件，触发UI变化          │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第3层】全局广播层 - DelegatesSubsystem                                │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: DelegatesSubsystem.h:62-64                                     │
│                                                                      │
│ UPROPERTY(BlueprintAssignable)                                       │
│ FOnMaskStateChanged VisibleChangeDelegate;                           │
│                                                                      │
│ // 委托定义: DelegatesSubsystem.h:13                                 │
│ DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(                         │
│     FOnMaskStateChanged,                                             │
│     bool, bIsRedMaskActive  // 参数：是否为红色面具                   │
│ );                                                                   │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             │ 广播: VisibleChangeDelegate(false)
                             │
              ┌──────────────┴──────────────┐
              │                             │
              ▼                             ▼
┌─────────────────────────┐   ┌─────────────────────────┐
│ 【第4层】订阅者1        │   │ 订阅者2: 蓝图UI等...     │
│ AEnemyCharacter         │   └─────────────────────────┘
├─────────────────────────┤
│ 订阅位置: EnemyCharacter.cpp:27-31 (BeginPlay)                       │
│                                                                      │
│ DS->VisibleChangeDelegate.AddDynamic(                                │
│     this, &AEnemyCharacter::HandleMaskStateChange                    │
│ );                                                                   │
│                         │
│ 回调方法: EnemyCharacter.cpp:44-49                                   │
│                         │
│ void AEnemyCharacter::HandleMaskStateChange(bool bNewMaskState)      │
│ {                                                                    │
│     // bNewMaskState = false (蓝色面具)                              │
│     // bVisibleUnderRedMask = true (此敌人在红色面具下可见)           │
│                                                                      │
│     bool bShouldBeVisible = (bVisibleUnderRedMask == bNewMaskState); │
│     //                    = (true == false)                          │
│     //                    = false                                    │
│                                                                      │
│     SetActorHiddenInGame(!bShouldBeVisible);                         │
│     //                   ↑                                           │
│     //              隐藏此敌人                                         │
│ }                                                                    │
└──────────────────────────────────────────────────────────────────────┘
```

### 面具可见性逻辑表

| 敌人属性 `bVisibleUnderRedMask` | 当前面具状态 | 敌人是否可见 |
|---------------------------------|-------------|---------|
| `true` (红色面具下可见) | 红色 (true) |  可见 |
| `true` (红色面具下可见) | 蓝色 (false) |  隐藏 |
| `false` (蓝色面具下可见) | 红色 (true) |  隐藏 |
| `false` (蓝色面具下可见) | 蓝色 (false) |  可见 |

### 双向同步机制

```
玩家按键 → 本地状态 + 全局广播
         ↓            ↓
    Hero UI更新   所有敌人更新可见性
```

---

## 开火闪光委托链

### 完整流程图

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        开火闪光委托完整流程                                 │
└─────────────────────────────────────────────────────────────────────────┘

触发源：玩家射击
┌──────────────────────────────────────────────────────────────────────┐
│ 文件: Hero.cpp:176-243                                               │
│ 方法: AHero::Fire()                                                  │
│ 代码: ExecuteFire();                                                 │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第1层】游戏逻辑层 - Hero                                              │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: Hero.cpp:267-283                                               │
│ 方法: AHero::ExecuteFire()                                           │
│                                                                      │
│ void AHero::ExecuteFire()                                            │
│ {                                                                    │
│     if (!CurrentWeapon) return;                                      │
│                                                                      │
│     // 步骤1: 武器开火                                                │
│     CurrentWeapon->Fire(PlayerAttack, GetDamageMultiplier(), ...);   │
│                                                                      │
│     // 步骤2: 触发蓝图闪白事件                                         │
│     OnFireFlashTriggered(); // 蓝图可实现的事件                        │
│                                                                      │
│     // 步骤3: 广播到全局子系统                                         │
│     if (UGameInstance* GI = GetWorld()->GetGameInstance())           │
│     {                                                                │
│         if (UDelegatesSubsystem* DS = GI->GetSubsystem<...>())       │
│         {                                                            │
│             DS->OnFireFlashDelegate.Broadcast(); // 无参数广播         │
│         }                                                            │
│     }                                                                │
│ }                                                                    │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             │ 双重通知机制：
                             ├─ OnFireFlashTriggered() → 蓝图事件
                             └─ OnFireFlashDelegate → 全局委托
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第2层】全局广播层 - DelegatesSubsystem                                │
├──────────────────────────────────────────────────────────────────────┤
│ 文件: DelegatesSubsystem.h:69-70                                     │
│                                                                      │
│ UPROPERTY(BlueprintAssignable)                                       │
│ FOnFireFlash OnFireFlashDelegate;                                    │
│                                                                      │
│ // 委托定义: DelegatesSubsystem.h:16                                 │
│ DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFireFlash);                    │
│ // 无参数委托                                                         │
└────────────────────────────┬─────────────────────────────────────────┘
                             │
                             ▼
┌──────────────────────────────────────────────────────────────────────┐
│ 【第3层】潜在订阅者                                                     │
├──────────────────────────────────────────────────────────────────────┤
│ - 屏幕闪白UI                                                          │
│ - 准星动画                                                            │
│ - 音效触发器                                                          │
│ - 摄像机震动                                                          │
│ - 其他视觉反馈...                                                     │
└──────────────────────────────────────────────────────────────────────┘
```

### 双重事件机制说明

```cpp
为什么同时有两个事件？

1. OnFireFlashTriggered() - 蓝图实现事件
   └─ 用途：在 Hero 蓝图类中直接实现面具闪白效果
   └─ 优点：不需要创建单独的UI Widget
   └─ 文件：Hero.h:64

2. OnFireFlashDelegate - 全局委托
   └─ 用途：其他C++ UI类可以订阅
   └─ 优点：支持多个订阅者，解耦设计
   └─ 文件：DelegatesSubsystem.h:70

设计意图：
├─ 简单场景：直接在蓝图中实现
└─ 复杂场景：多个UI模块订阅全局事件
```

---

## 完整流程图

### 所有委托关系总览

```
┌─────────────────────────────────────────────────────────────────────────┐
│                     Cyber2026 完整委托系统拓扑图                           │
└─────────────────────────────────────────────────────────────────────────┘

数据源层                中继层                  全局层                观察者层
───────────────────────────────────────────────────────────────────────────

┌─────────────┐      ┌─────────────┐      ┌──────────────┐      ┌─────────┐
│HealthComp   │      │   AHero     │      │  Delegates   │      │FightHud │
│             │─────▶│HandleHealth │─────▶│  Subsystem   │─────▶│         │
│OnHealthChg  │      │Changed()    │      │CurrentHealth │      │OnHealth │
│(绝对值)      │      │(转换百分比)  │      │Delegate      │      │Changed()│
└─────────────┘      └─────────────┘      │(百分比)       │      └─────────┘
                                           └──────────────┘
                     ┌─────────────┐              ▲
                     │   AHero     │              │
                     │UpdateStamina│──────────────┘
                     │Broadcast    │
                     │SPUpdate()   │─────▶CurrentSPDelegate ─────▶ FightHud
                     └─────────────┘
                                           ┌──────────────┐
┌─────────────┐      ┌─────────────┐      │VisibleChange │      ┌─────────┐
│HeroCtrl     │      │   AHero     │      │Delegate      │      │Enemy    │
│HandleChange │─────▶│ChangeMask   │─────▶│(面具状态)     │─────▶│HandleMsk│
│Mask()       │      │State()      │      └──────────────┘      │Change() │
└─────────────┘      └─────────────┘                            └─────────┘
                                           ┌──────────────┐
                     ┌─────────────┐      │OnFireFlash   │      ┌─────────┐
                     │   AHero     │      │Delegate      │      │UI闪白   │
                     │ExecuteFire()│─────▶│(无参数)       │─────▶│特效等... │
                     └─────────────┘      └──────────────┘      └─────────┘
                           │
                           │(同时)
                           ▼
                     OnFireFlashTriggered()
                     (蓝图实现事件)


图例说明：
─────▶  委托广播方向
┌────┐  组件/类
│    │
└────┘
```

---

## 解耦层次分析

### 层次1: 组件级解耦

```
┌─────────────────────────────────────────────────────────────┐
│ 组件化设计：HealthComponent                                  │
├─────────────────────────────────────────────────────────────┤
│ 优点：                                                       │
│  可复用：所有角色都能使用                                   │
│  独立测试：可单独测试生命值逻辑                             │
│  职责单一：只管理生命值，不管UI                             │
│                                                             │
│ 使用位置：                                                   │
│ - ACharacterBase                                            │
│ - AHero (继承)                                              │
│ - AEnemyCharacter (继承)                                    │
└─────────────────────────────────────────────────────────────┘
```

### 层次2: 角色级转发

```
┌─────────────────────────────────────────────────────────────┐
│ 转发模式：Hero 作为数据中转站                                 │
├─────────────────────────────────────────────────────────────┤
│ 职责：                                                       │
│ 1. 订阅组件事件                                              │
│ 2. 数据转换（绝对值 → 百分比）                               │
│ 3. 转发到全局子系统                                          │
│                                                             │
│ 为什么在 Hero 中转发？                                       │
│ ├─ Hero 知道自己的 MaxHealth                                │
│ ├─ Hero 负责游戏逻辑，适合做数据处理                          │
│ └─ 集中管理，便于维护                                        │
└─────────────────────────────────────────────────────────────┘
```

### 层次3: 全局子系统

```
┌─────────────────────────────────────────────────────────────┐
│ 全局事件总线：DelegatesSubsystem                             │
├─────────────────────────────────────────────────────────────┤
│ 特点：                                                       │
│  全局唯一：整个游戏只有一个实例                             │
│  生命周期：与 GameInstance 同生命周期                       │
│  任意访问：任何地方都能获取                                 │
│                                                             │
│ 获取方式：                                                   │
│ UGameInstance* GI = GetWorld()->GetGameInstance();          │
│ UDelegatesSubsystem* DS = GI->GetSubsystem<...>();          │
│                                                             │
│ 设计模式：发布-订阅模式（Pub-Sub）                            │
└─────────────────────────────────────────────────────────────┘
```

### 层次4: UI观察者

```
┌─────────────────────────────────────────────────────────────┐
│ 观察者模式：UI订阅全局事件                                    │
├─────────────────────────────────────────────────────────────┤
│ 优点：                                                       │
│  不依赖游戏对象：不需要知道 Hero 在哪里                     │
│  即插即用：新UI只需订阅委托                                │
│  自动更新：数据变化时自动收到通知                           │
│                                                             │
│ 生命周期管理：                                               │
│ NativeConstruct() → 订阅委托                                 │
│ NativeDestruct() → 取消订阅（防止悬空指针）                   │
└─────────────────────────────────────────────────────────────┘
```

---

## 所有委托代码映射表

### 完整委托清单

| # | 委托名称 | 委托类型 | 参数 | 定义位置 | 广播位置 | 订阅位置 |
|---|---------|---------|------|---------|---------|---------|
| **1** | `OnHealthChanged` | 组件本地 | `float CurrentHealth` | HealthComponent.h:9 | HealthComponent.cpp:38 | Hero.cpp:95 |
| **2** | `CurrentHealthDelegate` | 全局 | `float HealthPercent` | DelegatesSubsystem.h:46 | Hero.cpp:369 | FightHud.cpp:17 |
| **3** | `CurrentSPDelegate` | 全局 | `float SPPercent` | DelegatesSubsystem.h:55 | Hero.cpp:309 | FightHud.cpp:18 |
| **4** | `VisibleChangeDelegate` | 全局 | `bool bIsRedMaskActive` | DelegatesSubsystem.h:64 | HeroController.cpp:175 | EnemyCharacter.cpp:29 |
| **5** | `OnFireFlashDelegate` | 全局 | 无 | DelegatesSubsystem.h:70 | Hero.cpp:280 | (潜在订阅者) |
| **6** | `OnMaskStateChanged` | 蓝图事件 | `bool bIsRed` | Hero.h:62 | Hero.cpp:247 | (蓝图实现) |
| **7** | `OnFireFlashTriggered` | 蓝图事件 | 无 | Hero.h:66 | Hero.cpp:276 | (蓝图实现) |

### 详细代码位置

#### 委托1: OnHealthChanged

```cpp
// 定义
文件: HealthComponent.h:9
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthChangedDelegate, float, CurrentHealth);

// 声明实例
文件: HealthComponent.h:30
UPROPERTY(BlueprintAssignable, Category = "Health|Events")
FOnHealthChangedDelegate OnHealthChanged;

// 广播
文件: HealthComponent.cpp:38
OnHealthChanged.Broadcast(CurrentHealth);

// 订阅
文件: Hero.cpp:95 (BeginPlay)
HealthComponent->OnHealthChanged.AddDynamic(this, &AHero::HandleHealthChanged);

// 回调
文件: Hero.cpp:362-371
void AHero::HandleHealthChanged(float CurrentHealth)
{
    // 转发到全局子系统
}
```

#### 委托2: CurrentHealthDelegate

```cpp
// 定义
文件: DelegatesSubsystem.h:8
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealthPercentChanged, float, HealthPercent);

// 声明实例
文件: DelegatesSubsystem.h:44-46
UPROPERTY(BlueprintAssignable, Category = "Events|Health")
FOnHealthPercentChanged CurrentHealthDelegate;

// 广播
文件: Hero.cpp:369
DS->CurrentHealthDelegate.Broadcast(CurrentHealth / MaxHP);

// 订阅
文件: FightHud.cpp:17 (NativeConstruct)
DS->CurrentHealthDelegate.AddDynamic(this, &UFightHud::OnHealthPercentChanged);

// 取消订阅
文件: FightHud.cpp:30 (NativeDestruct)
DS->CurrentHealthDelegate.RemoveDynamic(this, &UFightHud::OnHealthPercentChanged);

// 回调
文件: FightHud.cpp:38-43
void UFightHud::OnHealthPercentChanged(float HealthPercent)
{
    if (HealthBar)
    {
        HealthBar->SetPercent(HealthPercent);
    }
}
```

#### 委托3: CurrentSPDelegate

```cpp
// 定义
文件: DelegatesSubsystem.h:10
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSPPercentChanged, float, SPPercent);

// 声明实例
文件: DelegatesSubsystem.h:53-55
UPROPERTY(BlueprintAssignable, Category = "Events|Stamina")
FOnSPPercentChanged CurrentSPDelegate;

// 广播
文件: Hero.cpp:309
DS->CurrentSPDelegate.Broadcast(GetSPPercent());

// 订阅
文件: FightHud.cpp:18
DS->CurrentSPDelegate.AddDynamic(this, &UFightHud::OnSPPercentChanged);

// 回调
文件: FightHud.cpp:46-51
void UFightHud::OnSPPercentChanged(float SPPercent)
{
    SPBar->SetPercent(SPPercent);
}
```

#### 委托4: VisibleChangeDelegate

```cpp
// 定义
文件: DelegatesSubsystem.h:13
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMaskStateChanged, bool, bIsRedMaskActive);

// 声明实例
文件: DelegatesSubsystem.h:62-64
UPROPERTY(BlueprintAssignable, Category = "Events|Mask")
FOnMaskStateChanged VisibleChangeDelegate;

// 广播
文件: HeroController.cpp:175
DS->VisibleChangeDelegate.Broadcast(Hero->GetMaskState());

// 订阅
文件: EnemyCharacter.cpp:29 (BeginPlay)
DS->VisibleChangeDelegate.AddDynamic(this, &AEnemyCharacter::HandleMaskStateChange);

// 回调
文件: EnemyCharacter.cpp:44-49
void AEnemyCharacter::HandleMaskStateChange(bool bNewMaskState)
{
    bool bShouldBeVisible = (bVisibleUnderRedMask == bNewMaskState);
    SetActorHiddenInGame(!bShouldBeVisible);
}
```

#### 委托5: OnFireFlashDelegate

```cpp
// 定义
文件: DelegatesSubsystem.h:16
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFireFlash);

// 声明实例
文件: DelegatesSubsystem.h:69-70
UPROPERTY(BlueprintAssignable, Category = "Events|Combat")
FOnFireFlash OnFireFlashDelegate;

// 广播
文件: Hero.cpp:280
DS->OnFireFlashDelegate.Broadcast();

// 订阅
(目前没有C++订阅者，蓝图可以订阅)
```

#### 蓝图事件6: OnMaskStateChanged

```cpp
// 声明
文件: Hero.h:62-63
UFUNCTION(BlueprintImplementableEvent, Category = "Mask|UI")
void OnMaskStateChanged(bool bIsRed);

// 调用
文件: Hero.cpp:247
OnMaskStateChanged(bMaskActive);

// 实现
在 Hero 蓝图类中实现（如 BP_Hero）
```

#### 蓝图事件7: OnFireFlashTriggered

```cpp
// 声明
文件: Hero.h:66
UFUNCTION(BlueprintImplementableEvent, Category = "Mask|UI")
void OnFireFlashTriggered();

// 调用
文件: Hero.cpp:276
OnFireFlashTriggered();

// 实现
在 Hero 蓝图类中实现
```

---

## 委托生命周期管理

### 订阅时机

```cpp
所有UI Widget在 NativeConstruct() 中订阅：

void UFightHud::NativeConstruct()
{
    Super::NativeConstruct();
    
    // 获取全局子系统
    UDelegatesSubsystem* DS = GetGameInstance()->GetSubsystem<UDelegatesSubsystem>();
    
    // 订阅所需的委托
    DS->CurrentHealthDelegate.AddDynamic(this, &UFightHud::OnHealthPercentChanged);
    DS->CurrentSPDelegate.AddDynamic(this, &UFightHud::OnSPPercentChanged);
}
```

### 取消订阅时机

```cpp
必须在 NativeDestruct() 中取消订阅，防止悬空指针：

void UFightHud::NativeDestruct()
{
    // 先取消订阅
    if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
    {
        if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
        {
            DS->CurrentHealthDelegate.RemoveDynamic(this, &UFightHud::OnHealthPercentChanged);
            DS->CurrentSPDelegate.RemoveDynamic(this, &UFightHud::OnSPPercentChanged);
        }
    }
    
    // 再调用父类
    Super::NativeDestruct();
}

为什么必须取消订阅？
┌─────────────────────────────────────────────────────────────┐
│ 问题场景：                                                   │
│ 1. Widget 被销毁（比如玩家死亡，FightHud 被移除）             │
│ 2. 但委托还持有 Widget 的指针                                │
│ 3. 后续委托广播时，尝试调用已销毁对象的方法                    │
│ 4. 崩溃（访问悬空指针）                                   │
│                                                             │
│ 解决方案：                                                   │
│ NativeDestruct() 中调用 RemoveDynamic()                     │
│ 确保对象销毁前清理所有订阅                                    │
└─────────────────────────────────────────────────────────────┘
```

---

## 设计模式总结

### 1. 观察者模式（Observer Pattern）

```
Subject (被观察者)        Observer (观察者)
┌──────────────┐         ┌──────────────┐
│HealthComp    │────────▶│    Hero      │
│              │ notify  │              │
│OnHealthChg   │         │HandleHealth  │
└──────────────┘         │Changed()     │
                         └──────────────┘
```

### 2. 中继/桥接模式（Relay/Bridge Pattern）

```
Data Source  →  Transformer  →  Global Bus  →  Consumers
   组件            Hero           子系统          UI们
(绝对值)        (转换数据)      (统一接口)     (显示层)
```

### 3. 发布-订阅模式（Pub-Sub Pattern）

```
发布者                    订阅者们
DelegatesSubsystem  ──┬──▶ FightHud
                      ├──▶ PauseWidget
                      ├──▶ SettlementWidget
                      └──▶ ...
```

---

## 优势总结

###  解耦优势

| 层次 | 传统方式（强耦合） | 委托系统（松耦合） |
|------|-------------------|-------------------|
| **UI → Hero** | 直接引用 Hero 对象 | 只订阅全局事件 |
| **UI → Component** | 需要找到 HealthComponent | 不需要知道组件存在 |
| **数据转换** | 每个UI重复计算 | Hero统一处理 |
| **添加新UI** | 需要修改 Hero 代码 | 只需订阅委托 |
| **测试** | 需要构造完整场景 | 可以独立测试 |

###  扩展性

```cpp
添加新的订阅者：
1. 创建新的Widget类
2. 在 NativeConstruct() 订阅委托
3. 实现回调方法
4. 完成！不需要修改任何现有代码
```

###  维护性

```cpp
修改数据格式：
├─ 只需修改 Hero::HandleHealthChanged()
├─ 所有UI自动获得新格式的数据
└─ 不需要修改每个UI的代码
```

---

## 常见问题 FAQ

### Q1: 为什么不直接在 HealthComponent 中广播百分比？

**A**: 因为 Component 不应该知道"最大值"是什么：
- HealthComponent 是通用组件，不同角色的 MaxHealth 可能不同
- Component 只负责存储和管理数据，不负责展示逻辑
- 百分比计算属于"展示层逻辑"，应该在需要的地方处理

### Q2: 为什么不让 UI 直接引用 Hero？

**A**: 违反了依赖倒置原则：
```cpp
× UI 依赖具体实现 (Hero)
├─ UI 需要知道 Hero 的存在
├─ UI 需要知道 Hero 的位置
└─ 如果换成其他角色类，UI 代码要改

√ UI 依赖抽象接口 (DelegatesSubsystem)
├─ UI 只订阅事件
├─ 不关心数据来源
└─ 数据源变化不影响 UI
```

### Q3: 全局子系统会不会有性能问题？

**A**: 完全不会：
- 委托是高效的函数指针调用
- 生命值变化不是每帧触发
- 现代CPU上，委托开销可以忽略不计
- 相比UI渲染，委托的开销微不足道

### Q4: 如果有多个玩家怎么办？

**A**: 当前设计适用于单人游戏。多人游戏可以：
```cpp
方案1: 每个玩家有自己的本地子系统
class UPlayerDelegatesSubsystem : public ULocalPlayerSubsystem { ... };

方案2: 委托参数带上玩家标识
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FOnHealthChanged, 
    APlayerState*, Player,
    float, HealthPercent
);

方案3: 使用 Gameplay Ability System (GAS)
```

---

## 总结：委托系统设计原则

### SOLID 原则应用

| 原则 | 应用 |
|------|------|
| **S** 单一职责 | HealthComponent 只管生命值<br>Hero 负责转发<br>UI 只负责显示 |
| **O** 开闭原则 | 添加新UI不需要修改现有代码 |
| **L** 里氏替换 | 所有UI都可以替换使用 |
| **I** 接口隔离 | UI只订阅需要的委托 |
| **D** 依赖倒置 | UI依赖抽象（委托），不依赖具体（Hero） |


UI 不主动查询数据，而是被动接收通知。

---

*文档版本: 1.0*  

*作者: YueC*

