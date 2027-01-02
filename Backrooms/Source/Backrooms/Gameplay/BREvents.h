// Narrative events without Level Blueprint: place an event sequence, choose what starts it and list its actions.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRTypes.h"
#include "BRData.h"
#include "BRCompanion.h"
#include "BREvents.generated.h"

class ABREventSequence;
class ABRMover;
class UBoxComponent;

/** One step of a sequence. New kinds of action = new small class (C++ or Blueprint). */
UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced, CollapseCategories)
class BACKROOMS_API UBRAction : public UObject
{
	GENERATED_BODY()
public:
	/** Wait for this step to end before the next one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bWait = true;

	virtual UWorld* GetWorld() const override { return GetOuter() && !HasAnyFlags(RF_ClassDefaultObject) ? GetOuter()->GetWorld() : nullptr; }
	virtual void Start(ABREventSequence* Seq) { ReceiveStart(Seq); }
	virtual bool IsDone(float Elapsed) { return true; }
	/** Remember how the level was placed / go back to it / jump to the final look (after loading a save) */
	virtual void Capture() {}
	virtual void Reset() {}
	virtual void ApplyFinal() {}

	UFUNCTION(BlueprintImplementableEvent, Category="Action", meta=(DisplayName="Start")) void ReceiveStart(ABREventSequence* Sequence);
};

UCLASS(meta=(DisplayName="Delay"))
class UBRAction_Delay : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") float Seconds = 1.f;
	virtual bool IsDone(float Elapsed) override;
};

/** Holds the sequence until nothing else is going on (inspection, chore, phone, dialogue...), so that no moment of the story is missed */
UCLASS(meta=(DisplayName="Wait until the player is free"))
class UBRAction_WaitFree : public UBRAction
{
	GENERATED_BODY()
public:
	/** Seconds without interruption */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") float Calm = 1.f;
	virtual void Start(ABREventSequence* Seq) override { FreeSince = -1.f; }
	virtual bool IsDone(float Elapsed) override;
private:
	float FreeSince = -1.f;
};

/** Takes the phone out of the pocket, as with the key P */
UCLASS(meta=(DisplayName="Open phone"))
class UBRAction_OpenPhone : public UBRAction
{
	GENERATED_BODY()
public:
	virtual void Start(ABREventSequence* Seq) override;
};

UCLASS(meta=(DisplayName="Set flags"))
class UBRAction_SetFlags : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TArray<FBRFlagChange> Flags;
	virtual void Start(ABREventSequence* Seq) override;
};

UCLASS(meta=(DisplayName="Raise event"))
class UBRAction_RaiseEvent : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FName Event;
	virtual void Start(ABREventSequence* Seq) override;
};

/** Plays the first dialogue whose conditions are met */
UCLASS(meta=(DisplayName="Dialogue"))
class UBRAction_Dialogue : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TArray<FBRConditionalDialogue> Dialogues;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TSoftObjectPtr<AActor> Speaker;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override;
private:
	UPROPERTY(Transient) TObjectPtr<UBRDialogue> Playing;
};

UCLASS(meta=(DisplayName="Objective"))
class UBRAction_Objective : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FName ObjectiveId;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bComplete = false;
	virtual void Start(ABREventSequence* Seq) override;
};

/** Shows or hides actors, optionally only while the player is not looking */
UCLASS(meta=(DisplayName="Show or hide actors"))
class UBRAction_SetVisible : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TArray<TSoftObjectPtr<AActor>> Actors;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bVisible = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bOnlyWhenUnseen = true;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override;
	virtual void Capture() override;
	virtual void Reset() override;
	virtual void ApplyFinal() override;
	/** Outside the view of the player, or behind something */
	static bool IsUnseen(const AActor* Actor);
private:
	void Set(bool bShow);
	bool bApplied = false;
	TArray<bool> Initial;
};

UCLASS(meta=(DisplayName="Lights"))
class UBRAction_Lights : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TArray<TSoftObjectPtr<AActor>> Lights;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bOn = true;
	/** Final intensity = placed intensity x this */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") float IntensityScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bChangeColor = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FLinearColor Color = FLinearColor::White;
	/** Seconds of flicker before the final state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") float Flicker = 0.f;
	virtual bool IsDone(float Elapsed) override;
	virtual void Capture() override;
	virtual void Reset() override;
	virtual void ApplyFinal() override;
private:
	struct FInitial { TWeakObjectPtr<class ULightComponent> Light; float Intensity; FLinearColor Color; bool bVisible; };
	TArray<FInitial> Initial;
};

UCLASS(meta=(DisplayName="Fade"))
class UBRAction_Fade : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bToBlack = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") float Seconds = 1.f;
	/** The player cannot move while the screen is black */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bLockPlayer = true;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override;
};

UCLASS(meta=(DisplayName="Title card"))
class UBRAction_Title : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FText Date;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") float Seconds = 4.f;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override;
};

UCLASS(meta=(DisplayName="Door"))
class UBRAction_Door : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TSoftObjectPtr<ABRMover> Door;
	/** 0 = no knocks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") int32 Knocks = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bUnlock = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bOpen = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bClose = false;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override { return Elapsed > Knocks * 0.45f; }
};

UCLASS(meta=(DisplayName="Phone message"))
class UBRAction_PhoneMessage : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FName Thread;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FText Text;
	virtual void Start(ABREventSequence* Seq) override;
};

UCLASS(meta=(DisplayName="Sound"))
class UBRAction_Sound : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TObjectPtr<USoundBase> Sound;
	/** Empty = not positioned in the world */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TSoftObjectPtr<AActor> At;
	virtual void Start(ABREventSequence* Seq) override;
};

UCLASS(meta=(DisplayName="Hint"))
class UBRAction_Hint : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FText Text;
	virtual void Start(ABREventSequence* Seq) override;
};

UCLASS(meta=(DisplayName="NPC order"))
class UBRAction_NPC : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TSoftObjectPtr<ABRCompanion> NPC;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") EBRCompanionMode Order = EBRCompanionMode::Follow;
	/** For WalkTo and Lead. With bWait the sequence goes on when the NPC arrives. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TSoftObjectPtr<AActor> Destination;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override;
};

UCLASS(meta=(DisplayName="Save or load"))
class UBRAction_Save : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FString Slot = TEXT("Backrooms");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") bool bLoad = false;
	virtual void Start(ABREventSequence* Seq) override;
};

UCLASS(meta=(DisplayName="Wake up"))
class UBRAction_WakeUp : public UBRAction
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TSoftObjectPtr<class ABRWakeUp> WakeUp;
	virtual void Start(ABREventSequence* Seq) override;
	virtual bool IsDone(float Elapsed) override;
};

/** Chain of actions. State saved as: 0 = not started, n = running action n-1, -1 = finished. */
UCLASS()
class BACKROOMS_API ABREventSequence : public AActor
{
	GENERATED_BODY()
public:
	ABREventSequence();

	/** Name in the debug panel */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence") FString Label;
	/** Starts when this named event is raised */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence|Start") FName OnEvent;
	/** Starts when the player enters the box */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence|Start") bool bOnEnterArea = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence|Start") bool bOnLevelStart = false;
	/** Starts by itself as soon as the conditions become true */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence|Start") bool bOnConditions = false;
	/** Always checked before starting */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence|Start") TArray<FBRCondition> Conditions;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence|Start") bool bOnce = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence") FName PersistentId;
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category="Sequence") TArray<TObjectPtr<UBRAction>> Actions;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sequence") TObjectPtr<UBoxComponent> Area;

	/** bForce ignores conditions and "once" (debug panel) */
	UFUNCTION(BlueprintCallable, Category="Backrooms|Events") bool Run(bool bForce = false);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Events") void Stop();
	UFUNCTION(BlueprintPure, Category="Backrooms|Events") bool IsRunning() const { return Index >= 0; }
	/** Jumps over the current wait (debug panel) */
	void SkipWait() { bSkip = true; }
	FName GetId() const { return Id; }
	int32 GetActionIndex() const { return Index; }
	float GetElapsed() const { return Elapsed; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UFUNCTION() void HandleEvent(FName Name) { if (!OnEvent.IsNone() && Name == OnEvent) Run(); }
	UFUNCTION() void HandleFlag(FName Flag, int32 Value) { if (bOnConditions) Run(); }
	UFUNCTION() void HandleReset();
	UFUNCTION() void HandleRestored();
	UFUNCTION() void HandleBeforeSave();
	UFUNCTION() void HandleOverlap(UPrimitiveComponent* A, AActor* Other, UPrimitiveComponent* B, int32 I, bool bSweep, const FHitResult& Hit);
	void StartAction(int32 NewIndex);

	/** Steps started without waiting (a flicker, a fade...) that still have to end */
	struct FBackground { int32 Action; float Elapsed; };
	TArray<FBackground> Background;
	int32 Index = -1;
	float Elapsed = 0.f;
	bool bFinished = false;
	bool bSkip = false;
	FName Id;
};
