// Reusable interactive objects. One class each; every variant is only data (meshes, numbers, conditions).
#pragma once

#include "CoreMinimal.h"
#include "BRInteraction.h"
#include "BRData.h"
#include "BRInteractiveActors.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class USphereComponent;
class UCameraComponent;

UENUM(BlueprintType)
enum class EBRMoveType : uint8 { Rotate, Slide };

/** Doors, drawers, cupboards, lids: anything that opens and closes. State bit 0 = not as placed, bit 1 = unlocked by the player. */
UCLASS()
class BACKROOMS_API ABRMover : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRMover();

	/** Fixed part: door frame, cabinet body... */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mover") TObjectPtr<UStaticMeshComponent> Frame;
	/** Hinge / rail. The leaf must have its own pivot on the hinge, as all the apartment meshes do. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mover") TObjectPtr<USceneComponent> Pivot;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mover") TObjectPtr<UStaticMeshComponent> Leaf;
	/** Optional second mesh that moves with the leaf (glass, handle) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mover") TObjectPtr<UStaticMeshComponent> LeafExtra;
	/** Solid volume of the leaf, sized automatically */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Mover") TObjectPtr<UBoxComponent> Blocker;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Peephole") TObjectPtr<USphereComponent> PeepholeTarget;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Peephole") TObjectPtr<UCameraComponent> PeepholeCamera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Peephole") TObjectPtr<UBRInteractableComponent> PeepholeInteractable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") EBRMoveType MoveType = EBRMoveType::Rotate;
	/** Where the hinge (origin of the leaf mesh) sits, relative to the frame */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") FVector HingeOffset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") float OpenAngle = 95.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") FVector SlideOffset = FVector(0, 30, 0);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") float Duration = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") bool bStartOpen = false;
	/** Actors that travel with the leaf, like the contents of a drawer */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Mover") TArray<TObjectPtr<AActor>> Contents;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lock") bool bLocked = false;
	/** Item that unlocks it. Empty = cannot be opened by the player, only by an event. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lock") FName KeyItem;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lock") FText LockedHint;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lock") FName LockedEvent;

	/** Door between two places although nobody knocks on it: the NPCs open it on their way */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") bool bPassage = false;

	/** Shows "Knock" on F: three knocks */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knock") bool bCanKnock = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knock") int32 KnockCount = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knock") float KnockInterval = 0.42f;
	/** Moments of the knocks, in seconds. Used when it has as many entries as knocks: the signal of the two friends. Empty = KnockInterval */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knock") TArray<float> KnockPattern = { 0.f, 0.25f, 1.05f };
	/** Raised after the last knock of the player */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Knock") FName KnockEvent;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") FName OpenedEvent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Peephole") bool bPeephole = false;
	/** Position on the leaf (local to the hinge) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Peephole") FVector PeepholeOffset = FVector(41, 0, 142);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Peephole") FName PeepholeEvent;
	/** Direction of the outside, local to the hinge */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Peephole") FVector PeepholeOutside = FVector(0, 1, 0);

	// Each moment of the movement has its own sound, so what is heard is what is seen
	/** Handle or latch, when the player grabs it */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> HandleSound;
	/** The leaf starts to move */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> OpenSound;
	/** Hinge or rail while it opens / closes; stops with the movement */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> MoveSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> CloseMoveSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float MoveVolume = 0.5f;
	/** Completely open: end of the rail, stop */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> OpenEndSound;
	/** The leaf hits the frame */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> CloseSound;
	/** Time between grabbing the handle and moving */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float HandleDelay = 0.f;
	/** 0 = stops softly when closing, 1 = arrives with speed */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Mover") float CloseSnap = 0.6f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> LockedSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> UnlockSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> KnockSound;

	UFUNCTION(BlueprintPure, Category="Mover") bool IsOpen() const { return ((State & 1) != 0) != bStartOpen; }
	UFUNCTION(BlueprintPure, Category="Mover") bool IsLocked() const { return bLocked && (State & 2) == 0; }
	UFUNCTION(BlueprintPure, Category="Mover") bool IsBlocked() const { return bBlocked; }
	/** What stopped the leaf the last time (debug) */
	UFUNCTION(BlueprintPure, Category="Mover") UPrimitiveComponent* GetBlockedBy() const { return BlockedBy.Get(); }
	UFUNCTION(BlueprintPure, Category="Mover") float GetOpenAlpha() const { return Alpha; }
	/** Used by events: ignores the lock */
	UFUNCTION(BlueprintCallable, Category="Mover") void SetOpen(bool bOpen);
	UFUNCTION(BlueprintCallable, Category="Mover") void Unlock() { SetState(State | 2); }
	UFUNCTION(BlueprintCallable, Category="Mover") void Knock(int32 Count = 3);

	virtual void OnConstruction(const FTransform& T) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	UFUNCTION() void HandlePeephole(EBRInputSlot Slot, APawn* Pawn);
	UFUNCTION() void HandleFlag(FName Flag, int32 Value) { if (bLocked) Refresh(); }
	void KnockOnce();
	FTransform PivotAt(float E) const;
	/** Place of the leaf (0..1) at a moment of the movement (0..1). Opening and closing have different rhythms. */
	float Eased(float A) const;
	FVector SoundPoint() const;
	void PlayMove(USoundBase* Sound);
	bool WouldHit(float A) const;
	/** Two leaves (or drawers) in the same place: this one at A, the other where it is now */
	bool Crosses(const ABRMover* Other, float A) const;
	void Refresh();

	float Alpha = 0.f, Wait = 0.f;
	bool bBlocked = false, bClosing = false, bStarted = false;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Moving;
	mutable TWeakObjectPtr<UPrimitiveComponent> BlockedBy;
	bool bPlayerKnock = false;
	int32 KnocksLeft = 0, KnocksTotal = 0;
	FTimerHandle KnockTimer;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> IgnoredWhileMoving;
};

/** Wall switch. State 1 = toggled from how the lamps were placed. */
UCLASS()
class BACKROOMS_API ABRLightSwitch : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRLightSwitch();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Switch") TObjectPtr<UStaticMeshComponent> Plate;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Switch") TObjectPtr<UStaticMeshComponent> Rocker;
	/** Every light component of these actors is switched */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Switch") TArray<TObjectPtr<AActor>> Lights;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Switch") bool bStartOn = true;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Switch") float RockerAngle = 8.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ClickSound;

	UFUNCTION(BlueprintPure, Category="Switch") bool IsOn() const { return bStartOn != (State == 1); }
	static void SetLightsOn(AActor* Actor, bool bOn);

protected:
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
};

/** Plain mesh with interaction options (verb, conditions, event). Radios, notes on a wall, buttons, beds... */
UCLASS()
class BACKROOMS_API ABRProp : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRProp();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Prop") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> UseSound;
protected:
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override { Play(UseSound, GetActorLocation()); }
};

/** Object that is picked up and examined in 3D. State 1 = taken. */
UCLASS()
class BACKROOMS_API ABRInspectable : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRInspectable();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") TObjectPtr<UBRItemData> Item;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Item") TObjectPtr<UBoxComponent> Bounds;

	/** Builds the meshes of an item under Parent. Also used by the inspection view. */
	static TArray<UStaticMeshComponent*> BuildParts(AActor* Owner, USceneComponent* Parent, const UBRItemData* Item);
	static void UpdateParts(const TArray<UStaticMeshComponent*>& Meshes, const UBRItemData* Item, float DeltaSeconds);
	static FBox PartsBounds(const UBRItemData* Item);

	void Take();
	UFUNCTION(BlueprintPure, Category="Inspectable") bool IsTaken() const { return State == 1; }
	/** False = inside something closed: neither seen nor used, whatever its own state is */
	UFUNCTION(BlueprintCallable, Category="Inspectable") void SetAvailable(bool bInAvailable);
	void SetInspecting(bool bInspecting);
	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	void BuildMeshes();

protected:
	bool bAvailable = true;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PartMeshes;
};

USTRUCT(BlueprintType)
struct FBRPlacedMesh
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") TObjectPtr<UStaticMesh> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") FTransform Transform;
};

/** Simple everyday activity: one use swaps "Before" for "After" and counts a step of an objective. State 1 = done. */
UCLASS()
class BACKROOMS_API ABRActivity : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Activity") FText Verb;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Activity") FName ObjectiveId;
	/** How many activities with this objective have to be used before it is completed */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Activity") int32 StepsNeeded = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Activity") TArray<FBRPlacedMesh> Before;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Activity") TArray<FBRPlacedMesh> After;
	/** Short fade to black that hides the missing animation. 0 = none */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Activity") float FadeTime = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> UseSound;

	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	void BuildMeshes();
protected:
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	void Finish();
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> BeforeMeshes;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> AfterMeshes;
	FTimerHandle FadeTimer;
	bool bBusy = false;
};
