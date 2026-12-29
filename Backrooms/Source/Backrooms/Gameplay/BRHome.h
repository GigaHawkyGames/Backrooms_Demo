// Things of the apartment: animated chores, wardrobe, rooms with their own sound.
#pragma once

#include "CoreMinimal.h"
#include "BRInteraction.h"
#include "BRHands.h"
#include "BRHome.generated.h"

class UAudioComponent;
class UBoxComponent;
class UReverbEffect;
class UStaticMeshComponent;

/** Mesh of a chore, seen only between two states */
USTRUCT(BlueprintType)
struct FBRChoreMesh
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") TObjectPtr<UStaticMesh> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") FTransform Transform;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") int32 FromState = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") int32 ToState = 0;
	/** Taken by the hands during the animation that ends ToState: hidden meanwhile */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Mesh") bool bTaken = false;
};

/**
 * Short everyday action with the hands of the player. One animation per use; State = how many are done, so an interrupted chore goes on where it was.
 * The player walks to Stand, cannot move while it lasts, and can leave with Q.
 */
UCLASS()
class BACKROOMS_API ABRChore : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRChore();
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") FText Verb;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") TArray<TObjectPtr<UBRHandAnim>> Animations;
	/** Feet of the player and where it faces, relative to this actor */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") FTransform Stand;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") TArray<FBRChoreMesh> Meshes;
	/** Object shared by several chores (watering can). Hidden while it is in the hand. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Chore") TObjectPtr<AActor> Tool;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") FName ObjectiveId;
	/** Steps of the objective, adding up every chore that has it */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") int32 StepsNeeded = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Chore") FName DoneEvent;
	/** Volume that can be aimed at */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Chore") TObjectPtr<UBoxComponent> Aim;

	UFUNCTION(BlueprintPure, Category="Chore") bool IsBusy() const { return bBusy; }
	UFUNCTION(BlueprintCallable, Category="Chore") void Cancel() { if (bBusy) End(false); }
	virtual void OnConstruction(const FTransform& T) override;
	virtual void Tick(float DeltaSeconds) override;
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	void Build();
	void Show();
	void End(bool bDone);
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Shown;
	TWeakObjectPtr<APawn> Player;
	FTransform From;
	float Walk = 0.f;
	bool bBusy = false, bPlaying = false;
};

/** Change of clothes behind a black screen. State 1 = used at least once. What is worn is the flag Player.Clothes. */
UCLASS()
class BACKROOMS_API ABRWardrobe : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRWardrobe();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Wardrobe") TObjectPtr<UStaticMeshComponent> Mesh;
	/** Whole front of the wardrobe, also over doors that are separate objects: anywhere on it can be aimed at */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Wardrobe") TObjectPtr<UBoxComponent> Aim;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wardrobe") float AimMargin = 6.f;
	virtual void OnConstruction(const FTransform& T) override;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wardrobe") float DarkTime = 2.6f;
	/** Can also go back to the night clothes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wardrobe") bool bBothWays = true;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> OpenSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ClothesSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> CloseSound;
	UFUNCTION(BlueprintPure, Category="Wardrobe") bool IsChanging() const { return bChanging; }
protected:
	virtual void BeginPlay() override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	UFUNCTION() void HandleFlag(FName Flag, int32 Value);
	void Refresh();
	bool bChanging = false;
	FTimerHandle Timers[4];
};

/** Room with its own background sound and echo, while the player is inside */
UCLASS()
class BACKROOMS_API ABRSoundZone : public AActor
{
	GENERATED_BODY()
public:
	ABRSoundZone();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<UBoxComponent> Box;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> Ambience;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float AmbienceVolume = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<UReverbEffect> Reverb;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float ReverbVolume = 0.5f;
	/** The highest one wins where two zones touch */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float Priority = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") float FadeTime = 0.8f;
	UFUNCTION(BlueprintPure, Category="Sound") bool IsInside() const { return bInside; }
	virtual void Tick(float DeltaSeconds) override;
protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Voice;
	bool bInside = false;
};
