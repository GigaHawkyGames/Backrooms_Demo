// Universal interaction: add BRInteractableComponent to ANY actor and it can be used with E / F.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "BRTypes.h"
#include "BRInteraction.generated.h"

class UPrimitiveComponent;
class UBRNarrativeSubsystem;
class USoundBase;
class USoundAttenuation;

USTRUCT(BlueprintType)
struct FBRInteractOption
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") EBRInputSlot Slot = EBRInputSlot::Primary;
	/** Text of the prompt: "Open", "Knock"... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") FText Verb;
	/** The option only shows when these are met */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") TArray<FBRCondition> Conditions;
	/** Named event raised on use. Any event sequence can listen to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") FName RaiseEvent;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") TArray<FBRFlagChange> SetFlags;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBRInteractSignature, EBRInputSlot, Slot, APawn*, Pawn);

UCLASS(ClassGroup="Backrooms", meta=(BlueprintSpawnableComponent))
class BACKROOMS_API UBRInteractableComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") TArray<FBRInteractOption> Options;
	/** Reach, measured from the eyes of the player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") float MaxDistance = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") bool bEnabled = true;
	/** Optional: only this component of the actor reacts (e.g. the peephole of a door). Empty = the whole actor. */
	UPROPERTY(BlueprintReadWrite, Category="Interaction") TObjectPtr<UPrimitiveComponent> TargetComponent;

	UPROPERTY(BlueprintAssignable) FBRInteractSignature OnInteract;

	const FBRInteractOption* FindOption(EBRInputSlot Slot) const;
	UFUNCTION(BlueprintCallable, Category="Interaction") void SetOption(EBRInputSlot Slot, FText Verb);
	UFUNCTION(BlueprintCallable, Category="Interaction") void ClearOption(EBRInputSlot Slot);
	UFUNCTION(BlueprintCallable, Category="Interaction") void Trigger(EBRInputSlot Slot, APawn* Pawn);

	static UBRInteractableComponent* Resolve(const FHitResult& Hit);
private:
	/** Two key events in the same instant count as one */
	double LastUse = -1.0;
};

/** Base of every interactive object: interaction component + persistent state (0 = as placed). */
UCLASS(Abstract)
class BACKROOMS_API ABRInteractiveActor : public AActor
{
	GENERATED_BODY()
public:
	ABRInteractiveActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Interaction") TObjectPtr<UBRInteractableComponent> Interactable;
	/** Save id. Empty = level name + actor name */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="State") FName PersistentId;
	/** Off: the object stays in the level but is not part of the game (not seen, not usable). Nothing is lost: turn it on again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="State") bool bInGame = true;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundAttenuation> Attenuation;

	static FName MakeId(const AActor* Actor, FName Override);
	static void SetActorPresent(AActor* Actor, bool bPresent);

	/** Whole state of the object in one integer, so it can be saved and restored */
	UFUNCTION(BlueprintPure, Category="State") int32 GetState() const { return State; }
	UFUNCTION(BlueprintCallable, Category="State") void SetState(int32 NewState, bool bInstant = false);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** Player used the object */
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) {}
	/** Make the object look like its State */
	virtual void ApplyState(bool bInstant) {}
	void Play(USoundBase* Sound, const FVector& At, float Volume = 1.f, float Pitch = 1.f) const;
	UBRNarrativeSubsystem* Story() const;
	static void Hint(const UObject* Context, const FText& Text);

	UFUNCTION() void HandleInteract(EBRInputSlot Slot, APawn* Pawn) { Use(Slot, Pawn); }
	UFUNCTION() void HandleReset();
	UFUNCTION() void HandleRestored();

	int32 State = 0;
	FName Id;
};
