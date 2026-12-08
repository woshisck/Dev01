# C++ Coding Style Guide

> Scope: all C++ source files (.h / .cpp) in the DevKit module  
> Audience: programmers  
> Related docs: [Coding Standards Overview](_README.md) | [GAS Standards](GAS.md)  
> Last updated: 2026-05-20

---

## Naming Rules

| Kind | Prefix / Rule | Example |
|---|---|---|
| Project UObject / AActor classes | `Yog` prefix | `AYogGameMode`, `UYogAbilitySystemComponent` |
| Gameplay Ability | `GA_` prefix | `UGA_MeleeAttack`, `UGA_PlayerDash` |
| AnimNotify | `AN_` prefix | `UAN_MeleeDamage` |
| AnimNotifyState | `ANS_` prefix | `UANS_AddGameplayTag` |
| BuffFlow node | `BFNode_` prefix | `UBFNode_HitStop` |
| DataAsset class | `*DataAsset` or `*DA` suffix | `URuneDataAsset`, `UMontageConfigDA` |
| bool member variable | `b` prefix | `bActiveComboNodeValid`, `bWasCancelled` |
| bool local variable | `b` prefix | `bool bFound = false;` |
| File-local helper function | `static`, named `ModuleName_FuncName` (no anonymous namespace, see below) | `MeleeAttack_FrameToMontageTime` |
| Static constant GameplayTag | `static const FGameplayTag TAG_Xxx` | `static const FGameplayTag TAG_ActDamage` |

---

## File Structure

### Header (.h)

```
#pragma once

#include "CoreMinimal.h"
#include <UE headers>
#include "Xxx.generated.h"   // always the last include

// Forward declarations (only for types used by pointer/reference)
class UFoo;

UCLASS()
class DEVKIT_API UMyClass : public UBase
{
    GENERATED_BODY()

public:
    // 1. Constructor
    // 2. public UPROPERTY (Blueprint-visible config)
    // 3. public methods

protected:
    // virtual overrides (ActivateAbility / Tick, etc.)
    // methods that subclasses need to call

private:
    // UFUNCTION callbacks (OnMontageCompleted, etc.)
    // internal state variables
    // internal helper methods
};
```

### Source (.cpp)

```
#include "Module/MyClass.h"   // the matching header is always the first line

// UE engine headers
#include "AbilitySystemComponent.h"

// Project headers (grouped by subsystem, alphabetical within a group)
#include "AbilitySystem/..."
#include "Character/..."
#include "Component/..."

// File-local helper functions / constants: just use static
static bool MyClass_IsTargetValid(const AActor* Actor)
{
    return IsValid(Actor);
}

// File-local types: declare them bare, and use a file-name prefix to keep them globally unique
struct FMyClassLocalHelper
{
    int32 Index = INDEX_NONE;
};
```

### Anonymous Namespaces Are Forbidden

**Never write an anonymous `namespace {}` in a `.cpp` file.** This is a hard rule with no exceptions.

The previous standard required file-local helpers to be wrapped in anonymous namespaces. That left 176
such blocks across the codebase, adding an extra level of indentation to every file for almost no
benefit. They have all been removed.

Replacement forms:

| File-local item | How to write it |
|---|---|
| Functions, template functions | `static` (for templates, put it after the `template <...>` line) |
| Constants, variables | `static` (`static constexpr` / `static const`) |
| `struct` / `class` / `enum` / `using` / `typedef` | Declare bare, with no namespace; rely on a **file-name prefix** to keep the name globally unique |

```cpp
template <typename TAttributeSet>
static TAttributeSet* GetMutableRegisteredAttributeSet(UAbilitySystemComponent* ASC)
{
    ...
}
```

#### Why Types Need a File-Name Prefix

The `DevKit` runtime module has unity builds enabled (`bUseUnity` defaults to `true`), so several
`.cpp` files are concatenated into a single translation unit. Functions and variables are protected
by `static`, so duplicate names do not collide. But `static` cannot be applied to a type, so if a
file-local `struct` shares a name with a `struct` in another `.cpp`, it is redefined inside the unity
block. This error only appears in some build configurations and vanishes when a single file is
recompiled, which makes it very hard to track down.

File-local types must therefore carry a prefix taken from their file or system, so the name is
naturally unique:

```cpp
// PortalPreviewWidget.cpp
struct FPortalPreviewRoomTypeStyle { ... };   // not FRoomTypeStyle

// GA_MeleeAttack.cpp
struct FMeleeAttackComboEntry { ... };        // not FComboEntry
```

Functions keep following the `ModuleName_FuncName` naming, which makes same-named helpers easy to
tell apart in the debugger and profiler.

> Namespaces are not banned across the board: using a named `namespace` in a header (such as
> `YogStateTree` or `CombatVFXCascade`) to group a set of public APIs is still fine. Only anonymous
> namespaces in `.cpp` files are forbidden.

---

## Formatting

### Brace Style

All code blocks use **Allman style**, with no exceptions: the opening brace always goes on its own line.

This applies to function bodies, class bodies, if / for / while / switch, lambdas, and initializer-list blocks.

```cpp
void UGA_MeleeAttack::ActivateAbility(...)
{
    if (!Montage)
    {
        EndAbility(...);
        return;
    }

    for (AActor* Actor : Actors)
    {
        Actor->Destroy();
    }

    auto Callback = [this]()
    {
        DoSomething();
    };
}
```

**Do not** put the opening brace on the same line:

```cpp
// Wrong
void Foo() {
if (bFlag) {
```

### Indentation and Alignment

- Indentation: **1 Tab** (matches the UE default)
- Consecutive assignments in the same group may align their equals signs, but keep it consistent within a statement block:

```cpp
bActiveComboNodeValid       = false;
bCombatDeckFromDashSave     = false;
ActiveAttackGuid.Invalidate();
```

- In long parameter lists, align every argument after the first to the column of the first argument:

```cpp
UYogAbilityTask_PlayMontageAndWaitForEvent::PlayMontageAndWaitForEvent(
    this,
    NAME_None,
    Montage,
    DamageEventTags,
    AttackSpeedRate,
    NAME_None,
    true,
    1.0f);
```

---

## Pointer and Memory Safety

| Situation | Practice |
|---|---|
| Non-owning UObject reference (held across frames) | `TWeakObjectPtr<T>` |
| Check before use | `IsValid(Ptr)` or `Ptr != nullptr` |
| A UObject must not be owned through a raw pointer | Use `UPROPERTY()` so the GC tracks it |
| Map key is a UObject* | `TObjectKey<T>` instead of a raw pointer |
| ASC / Component obtained temporarily | Local variable, used immediately, not cached |

```cpp
// Correct
if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
{
    ASC->AddLooseGameplayTag(...);
}

// Cross-frame reference
TWeakObjectPtr<UAbilitySystemComponent> WeakASC(CombatCardASC);
```

---

## GameplayTag Usage Rules

```cpp
// Hot-path tags -> static const, avoids a per-frame string lookup
static const FGameplayTag TAG_CanCombo =
    FGameplayTag::RequestGameplayTag(TEXT("Character.State.Window.CanCombo"));

// One-off use -> inline is fine
ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("Buff.Status.Attacking")));

// Never declare a static FGameplayTag member in a header (construction order is undefined)
```

---

## Comment Rules

Write a comment only when the **WHY is non-obvious**: a hidden constraint, a subtle invariant, or a workaround for a specific bug.

```cpp
// Must be cleared before Super::ActivateAbility, otherwise stale frame data pollutes the new activation on retrigger.
bActiveComboNodeValid = false;
```

**Do not** write comments that describe what the code does (good names already say that):

```cpp
// Don't do this:
// Get the player character
APlayerCharacterBase* PlayerOwner = Cast<APlayerCharacterBase>(...);
```

**All comments must be in English only. Never use Chinese in code comments.**

When writing doc files (`.md`), CJK and Latin characters must be separated by a space: `GA_Dead 激活时` not `GA_Dead激活时`.

---

## Early Return Pattern

Prefer early returns to reduce nesting:

```cpp
void UGA_MeleeAttack::TryStartEnemyRadialLunge()
{
    if (!ActiveEnemyAttackContext.bValid) return;

    ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo());
    AActor* TargetActor = ActiveEnemyAttackContext.TargetActor.Get();
    if (!Character || !TargetActor) return;

    // Main logic
}
```

---

## Float Comparison

```cpp
// Compare floats for equality
FMath::IsNearlyEqual(A, B, KINDA_SMALL_NUMBER)

// Compare against zero
FMath::IsNearlyZero(Value)

// Guard against division by zero
const float Rate = (PlayRate > KINDA_SMALL_NUMBER) ? PlayRate : 1.0f;
```

---

## Lambda Rules

- List captured variables explicitly; do not use the `[=]` / `[&]` capture-all forms
- For cross-frame lambdas, capture UObjects through `TWeakObjectPtr` and check `IsValid` before use
- When the type is complex, declare the lambda with `auto`, but keep the parameter types explicit

```cpp
TWeakObjectPtr<UAbilitySystemComponent> WeakASC(CombatCardASC);
GetWorld()->GetTimerManager().SetTimerForNextTick(
    FTimerDelegate::CreateLambda([WeakASC, PreAttack]()
    {
        if (UAbilitySystemComponent* ASC = WeakASC.Get())
        {
            ASC->SetNumericAttributeBase(..., PreAttack);
        }
    }));
```

---

## UPROPERTY Specifier Rules

| Situation | Specifier |
|---|---|
| Designer configures it in the BP defaults | `EditDefaultsOnly` |
| Read-only at runtime (readable from Blueprint) | `BlueprintReadOnly` |
| Read-write at runtime | `BlueprintReadWrite` |
| Pure internal state, not exposed | No `UPROPERTY` (not GC-tracked), or an empty `UPROPERTY()` (GC-tracked but not exposed to the editor) |
| Category | Named after the subsystem, e.g. `"Attack"`, `"Combo"`, `"CombatDeck"` |

```cpp
// Designer config
UPROPERTY(EditDefaultsOnly, Category = "Attack")
TSubclassOf<UGameplayEffect> StatBeforeATKEffect;

// GC-tracked internal pointer
UPROPERTY()
TObjectPtr<UAN_MeleeDamage> CachedDamageNotify;
```

---

## Common Pitfalls

| Problem | Rule |
|---|---|
| `EndAbility` does not call `Super` | It must, otherwise the GA is never released |
| Modifying state in `CanActivateAbility` | Forbidden, it is a `const` method; use `mutable` if you need to cache |
| Raw UObject* held across frames | Use `TWeakObjectPtr` + an `IsValid` check |
| Hot-path `RequestGameplayTag` string lookups | Cache as `static const FGameplayTag` |
| Anonymous `namespace {}` in a `.cpp` | Forbidden; use `static` for functions / constants, and declare local types bare with a file-name prefix |
| `float` division without checking the divisor | Check with `> KINDA_SMALL_NUMBER` |
