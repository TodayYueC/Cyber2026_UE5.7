# Cyber2026 代码架构文档

## 目录

1. [项目概述](#项目概述)
2. [架构设计理念](#架构设计理念)
3. [模块结构](#模块结构)
4. [核心系统详解](#核心系统详解)
5. [类关系图](#类关系图)
6. [重构改进说明](#重构改进说明)
7. [最佳实践指南](#最佳实践指南)

---

## 项目概述

**Cyber2026** 是一款赛博朋克风格的节奏射击游戏。游戏的核心玩法结合了节奏游戏和第一人称射击，玩家需要在音乐节拍的判定窗口内射击来获得伤害加成。

### 核心玩法特性

| 特性 | 描述 |
|------|------|
| 节奏射击 | 玩家在节拍窗口内射击可获得伤害倍率加成 |
| 面具系统 | 切换红/蓝面具影响不同敌人的可见性 |
| 体力系统 | 冲刺消耗体力，卡点射击恢复体力 |
| 连击系统 | 连续卡点射击获得递增的伤害倍率（最高2倍） |

---

## 架构设计理念

### 1. 组件化设计 (Composition over Inheritance)

项目采用组件化设计，将功能拆分到独立的组件中：

```
ACharacterBase
├── UHealthComponent (生命值管理)
├── USkeletalMeshComponent (视觉表现)
└── UCapsuleComponent (碰撞检测)
```

**优势**：
- 功能模块化，易于复用
- 降低类之间的耦合度
- 便于单独测试和调试

### 2. 事件驱动架构 (Event-Driven Architecture)

通过 `UDelegatesSubsystem` 实现全局事件广播，解耦游戏逻辑和UI：

```
游戏逻辑层                    事件层                        UI层
┌─────────┐              ┌──────────────────┐         ┌──────────┐
│ AHero   │──Broadcast──▶│UDelegatesSubsystem│◀──Bind─│UFightHud │
└─────────┘              └──────────────────┘         └──────────┘
```

**优势**：
- UI 不需要直接引用游戏对象
- 支持多个订阅者响应同一事件
- 便于添加新的 UI 元素

### 3. 分层职责 (Separation of Concerns)

```
┌─────────────────────────────────────────────────────────────────┐
│                         控制层 (Controllers)                     │
│  AHeroController - 处理输入、管理UI                               │
│  AEnemyController - AI行为控制                                    │
├─────────────────────────────────────────────────────────────────┤
│                         角色层 (Characters)                       │
│  AHero - 玩家角色逻辑                                             │
│  AEnemyCharacter - 敌人角色逻辑                                   │
├─────────────────────────────────────────────────────────────────┤
│                         组件层 (Components)                       │
│  UHealthComponent - 生命值管理                                    │
├─────────────────────────────────────────────────────────────────┤
│                         系统层 (Subsystems)                       │
│  UDelegatesSubsystem - 全局事件广播                               │
└─────────────────────────────────────────────────────────────────┘
```

---

## 模块结构

### 目录结构

```
Source/Cyber2026/
├── Cyber2026.h/cpp           # 主模块入口
├── Cyber2026.Build.cs        # 构建配置
├── Public/                   # 公开头文件
│   ├── Character/
│   │   ├── CharacterBase.h   # 角色基类
│   │   ├── Hero.h            # 玩家角色
│   │   └── EnemyCharacter.h  # 敌人角色
│   ├── Component/
│   │   └── HealthComponent.h # 生命值组件
│   ├── Subsystem/
│   │   └── DelegatesSubsystem.h # 全局事件子系统
│   ├── System/
│   │   ├── HeroController.h  # 玩家控制器
│   │   └── EnemyController.h # 敌人AI控制器
│   ├── UI/
│   │   ├── FightHud.h        # 战斗HUD
│   │   └── TimeWidget.h      # 计时器Widget
│   └── Weapon/
│       └── Weapon.h          # 武器类
└── Private/                  # 私有实现文件
    └── [对应的.cpp文件]
```

### 模块依赖

```csharp
// Cyber2026.Build.cs
PublicDependencyModuleNames:
├── Core           # UE核心
├── CoreUObject    # UObject系统
├── Engine         # 引擎功能
├── InputCore      # 输入基础
├── EnhancedInput  # 增强输入系统
├── AIModule       # AI模块
├── UMG            # UI框架
└── Niagara        # 粒子系统

PrivateDependencyModuleNames:
├── Slate          # UI底层
└── SlateCore      # UI核心
```

---

## 核心系统详解

### 1. 角色系统 (Character System)

#### ACharacterBase - 角色基类

```cpp
UCLASS(Abstract)
class ACharacterBase : public ACharacter
{
    // 生命值组件
    UHealthComponent* HealthComponent;
    
    // 死亡特效
    USoundBase* DeathSound;
    UNiagaraSystem* DeathParticle;
    
    // 核心方法
    virtual float TakeDamage(...) override;
    virtual void Death();
};
```

**设计说明**：
- 标记为 `Abstract`，不能直接实例化
- 关闭默认 Tick 以优化性能（子类按需开启）
- 使用 `TObjectPtr` 智能指针增强安全性
- 使用位域 (`uint8 : 1`) 优化布尔变量内存

#### AHero - 玩家角色

```cpp
UCLASS()
class AHero : public ACharacterBase
{
    // 节奏射击系统
    float BeatDuration;      // 节拍周期
    float BeatTolerance;     // 判定窗口
    float CurrentBeatTime;   // 当前时间
    
    // 体力系统
    float MaxSP, CurrentSP;
    float SprintConsumptionRate;
    float SPRegenRate;
    
    // 面具系统
    bool bMaskActive;
    
    // 连击系统
    int32 SequentialShotCount;
};
```

**节奏射击算法**：

```
时间轴: |-------|-------|-------|
        0      0.25    0.75    1.0
              ↑               ↑
           Late Hit       Early Hit
           (立即开火)     (延迟到节拍点开火)
```

```cpp
// Late Hit: CurrentBeatTime <= BeatTolerance
if (bIsLateHit) {
    ExecuteFire(); // 立即开火
}
// Early Hit: CurrentBeatTime >= BeatDuration - BeatTolerance
else if (bIsEarlyHit) {
    float TimeToBeat = BeatDuration - CurrentBeatTime;
    SetTimer(ExecuteFire, TimeToBeat); // 延迟开火
}
```

**连击伤害倍率表**：

| 连击数 | 伤害倍率 |
|--------|----------|
| 1-4    | 1.0x     |
| 5-9    | 1.1x     |
| 10-19  | 1.2x     |
| 20-39  | 1.4x     |
| 40+    | 2.0x     |

#### AEnemyCharacter - 敌人角色

```cpp
UCLASS()
class AEnemyCharacter : public ACharacterBase
{
    // 可见性系统
    bool bVisibleUnderRedMask;
    
    // 战斗属性
    float Defense;
    
    // 死亡连锁
    virtual void Death() override; // 对周围敌人造成伤害
};
```

**死亡连锁机制**：
- 敌人死亡时检测 1 米范围内的其他敌人
- 对范围内敌人造成 50 点伤害
- 可触发连锁反应

---

### 2. 组件系统 (Component System)

#### UHealthComponent - 生命值组件

```cpp
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class UHealthComponent : public UActorComponent
{
    float MaxHealth = 100.0f;
    float CurrentHealth;
    
    // 事件委托
    FOnHealthChangedDelegate OnHealthChanged;
    
    // 公开接口
    float TakeDamage(float DamageAmount);
    float Heal(float HealAmount);
};
```

**设计改进**：
- 返回实际造成的伤害/治疗量
- 仅在值变化时广播事件
- 添加 `Heal()` 方法支持治疗
- 添加 `IsAlive()` 便捷查询

---

### 3. 输入系统 (Input System)

使用 UE5 增强输入系统 (Enhanced Input)：

```cpp
// 输入动作绑定
MoveAction      → HandleMove()
LookAction      → HandleLook()
FireAction      → HandleFireStarted/Completed()
ChangeMaskAction → HandleChangeMask()
SprintAction    → HandleSprintStarted/Completed()
PauseAction     → HandleTogglePause()

// 调试按键
H → HandleDebugHeal()
B → HandleToggleFireMode()
```

**输入处理流程**：

```
[玩家输入] → [AHeroController] → [AHero]
                ↓
           处理UI逻辑
           管理输入模式
```

---

### 4. UI 系统 (UI System)

#### 事件驱动更新

```cpp
// UFightHud
void NativeConstruct() {
    DS->CurrentHealthDelegate.AddDynamic(this, &OnHealthPercentChanged);
    DS->CurrentSPDelegate.AddDynamic(this, &OnSPPercentChanged);
}

void NativeDestruct() {
    DS->CurrentHealthDelegate.RemoveDynamic(...); // 防止悬空指针
    DS->CurrentSPDelegate.RemoveDynamic(...);
}
```

**设计改进**：
- 在 `NativeDestruct` 中取消订阅，防止内存泄漏
- 使用空指针检查增强安全性

---

### 5. 武器系统 (Weapon System)

#### 伤害计算公式

```
FinalDamage = (PlayerAttack - EnemyDefense) × BalanceConstant × Multiplier × RandomFactor

其中：
- PlayerAttack: 玩家基础攻击力 (默认 25)
- EnemyDefense: 敌人防御力 (默认 5)
- BalanceConstant: 平衡常数 (默认 1.0)
- Multiplier: 连击伤害倍率 (1.0 - 2.0)
- RandomFactor: 随机浮动 (0.9 - 1.1)
```

**射击流程**：

```
Fire() 
├── PlayMuzzleFlash()        # 枪口特效
├── PerformLineTrace()       # 射线检测
│   ├── Hit Enemy?
│   │   ├── PlayHitSound()
│   │   ├── PlayImpactEffect()
│   │   └── ApplyDamage()
│   └── Hit Other/Miss?
│       └── PlayMissSound()
```

---

## 类关系图

```
                         ┌─────────────────┐
                         │   ACharacter    │
                         └────────┬────────┘
                                  │
                         ┌────────▼────────┐
                         │ ACharacterBase  │
                         │                 │
                         │ +HealthComponent│
                         │ +DeathSound     │
                         │ +DeathParticle  │
                         │ +TakeDamage()   │
                         │ +Death()        │
                         └────────┬────────┘
                    ┌─────────────┴─────────────┐
                    │                           │
           ┌────────▼────────┐         ┌────────▼────────┐
           │     AHero       │         │ AEnemyCharacter │
           │                 │         │                 │
           │ +Camera         │         │ +Defense        │
           │ +SpringArm      │         │ +VisibleUnder   │
           │ +CurrentWeapon  │         │  RedMask        │
           │ +Fire()         │         │ +Death()        │
           │ +ChangeMask()   │         └─────────────────┘
           │ +StartSprint()  │                  │
           └────────┬────────┘                  │
                    │                           │
        controlled by                   controlled by
                    │                           │
           ┌────────▼────────┐         ┌────────▼────────┐
           │ AHeroController │         │ AEnemyController│
           │                 │         │                 │
           │ +InputActions   │         │ +BehaviorTree   │
           │ +UI Widgets     │         │ (TODO)          │
           │ +HandleMove()   │         └─────────────────┘
           │ +HandleFire()   │
           └─────────────────┘
                    │
              broadcasts
                    │
           ┌────────▼────────┐
           │UDelegatesSubsystem│
           │                   │
           │ +HealthDelegate   │
           │ +SPDelegate       │
           │ +MaskDelegate     │
           │ +FireFlashDelegate│
           └────────┬─────────┘
                    │
              listened by
                    │
           ┌────────▼────────┐
           │   UFightHud     │
           │                 │
           │ +HealthBar      │
           │ +SPBar          │
           └─────────────────┘
```

---

## 重构改进说明

### 1. 代码规范化

| 改进项 | 原代码 | 重构后 |
|--------|--------|--------|
| 版权声明 | `// Fill out your copyright notice...` | `// Copyright 2026 Cyber2026 Project. All Rights Reserved.` |
| 命名规范 | `bMask`, `ChangebMask()` | `bMaskActive`, `ChangeMaskState()` |
| 指针类型 | `class UComponent* Comp;` | `TObjectPtr<UComponent> Comp;` |
| 布尔变量 | `bool bValue = false;` | `uint8 bValue : 1;` (位域) |

### 2. 性能优化

| 改进项 | 说明 |
|--------|------|
| 关闭不必要的 Tick | `CharacterBase` 默认关闭 Tick，`Weapon` 关闭 Tick |
| 使用 const 引用 | 循环中使用 `for (const AActor* Actor : Actors)` |
| 提前返回 | 使用 Guard Clause 减少嵌套 |
| 缓存计算结果 | 使用 `const` 局部变量存储中间结果 |

### 3. 安全性增强

```cpp
// 原代码
if (GetWorld() && GetWorld()->GetGameInstance())
{
    if (UDelegatesSubsystem* DS = GetWorld()->GetGameInstance()->GetSubsystem<UDelegatesSubsystem>())
    {
        DS->Broadcast(...);
    }
}

// 重构后
if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
{
    if (UDelegatesSubsystem* DS = GI->GetSubsystem<UDelegatesSubsystem>())
    {
        DS->Broadcast(...);
    }
}
```

### 4. 代码组织

- **提取方法**：将复杂逻辑拆分为小方法
  - `UpdateStamina()` - 更新体力
  - `BroadcastSPUpdate()` - 广播体力变化
  - `UpdateEnemyProximityWarning()` - 敌人接近检测
  - `PerformLineTrace()` - 执行射线检测
  - `PlayMuzzleFlash()` - 播放枪口特效
  - `PlayImpactEffect()` - 播放击中特效

- **使用常量命名空间**：
```cpp
namespace HeroConstants
{
    constexpr float DefaultWalkSpeed = 300.0f;
    constexpr float SprintSpeed = 600.0f;
    constexpr float EnemyProximityWarningDistance = 300.0f;
}
```

### 5. 文档完善

- 每个类添加详细的类说明注释
- 每个重要属性添加 `/** */` 文档注释
- 使用 `//~ Begin/End Interface` 标记接口实现
- 使用 `// ==================== 分区 ====================` 组织代码

---

## 最佳实践指南

### 添加新角色类型

1. 创建新类继承 `ACharacterBase`
2. 如需特殊生命值行为，订阅 `HealthComponent->OnHealthChanged`
3. 如需自定义死亡逻辑，重写 `Death()` 方法

### 添加新 UI Widget

1. 创建新 Widget 类继承 `UUserWidget`
2. 在 `NativeConstruct()` 中订阅 `UDelegatesSubsystem` 事件
3. 在 `NativeDestruct()` 中取消订阅
4. 在 `AHeroController` 中添加配置和管理逻辑

### 添加新武器类型

1. 创建新类继承 `AWeapon`
2. 重写 `Fire()` 方法实现特殊射击逻辑
3. 在 `AHero::StarterWeaponClass` 或武器系统中配置

### 添加新输入动作

1. 在编辑器中创建 `InputAction` 资产
2. 添加到 `InputMappingContext`
3. 在 `AHeroController` 中添加 `UInputAction*` 属性
4. 在 `SetupInputComponent()` 中绑定处理函数

---

## 变量命名规范

| 前缀 | 含义 | 示例 |
|------|------|------|
| `b` | 布尔值 | `bIsActive`, `bMaskActive` |
| `n` | 整数 | `nCount` (可选) |
| `f` | 浮点数 | `fDuration` (可选) |
| `On` | 事件/委托 | `OnHealthChanged`, `OnFireFlash` |
| `Handle` | 事件处理函数 | `HandleMove`, `HandleFire` |
| `Max/Min` | 最大/最小值 | `MaxHealth`, `MinDamage` |
| `Current` | 当前值 | `CurrentHealth`, `CurrentSP` |

---

## 文件命名规范

| 类型 | 命名规则 | 示例 |
|------|----------|------|
| 角色类 | 描述性名称 | `Hero.h`, `EnemyCharacter.h` |
| 组件类 | 功能 + Component | `HealthComponent.h` |
| Widget类 | 功能描述 | `FightHud.h`, `TimeWidget.h` |
| 控制器类 | 角色名 + Controller | `HeroController.h`, `EnemyController.h` |
| 子系统类 | 功能 + Subsystem | `DelegatesSubsystem.h` |

---

## 待办事项 (TODO)

- [ ] 实现 `AEnemyController` 的行为树 AI
- [ ] 添加武器切换系统
- [ ] 实现更多类型的敌人
- [ ] 添加音乐节拍同步系统
- [ ] 实现存档/读档功能
- [ ] 添加网络多人支持

---

## 版本历史

| 版本 | 日期 | 描述 |
|------|------|------|
| 1.0 | 2026-02-08 | 初始重构完成 |

---

*文档生成时间: 2026年2月8日*
*Cyber2026 开发团队*

