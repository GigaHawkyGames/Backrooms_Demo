// NPC that waits, walks to a place, follows the player or leads the way. Needs a NavMesh in the level.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BRInteraction.h"
#include "BRData.h"
#include "BRCompanion.generated.h"

UENUM(BlueprintType)
enum class EBRCompanionMode : uint8
{
	Wait,
	WalkTo,		// goes to the destination without caring about the player
	Follow,		// stays near the player
	Lead		// walks to the destination and stops whenever the player falls behind
};

UCLASS()
class BACKROOMS_API ABRCompanion : public ACharacter
{
	GENERATED_BODY()
public:
	ABRCompanion();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion") TObjectPtr<UBRInteractableComponent> Interactable;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float WalkSpeed = 190.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float RunSpeed = 380.f;
	/** Follow: distance kept from the player */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float FollowDistance = 190.f;
	/** Follow: runs when the player is further than this */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float RunDistance = 550.f;
	/** Lead: stops when the player is further than WaitDistance, goes on when closer than ResumeDistance */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float WaitDistance = 480.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") float ResumeDistance = 300.f;
	/** E = Talk: first match wins */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") TArray<FBRConditionalDialogue> Conversations;
	/** Said when the player falls behind */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") TObjectPtr<UBRDialogue> LeftBehindDialogue;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") FName ArrivedEvent;
	/** Opens the closed doors in the way. Never the locked ones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Companion") bool bOpensDoors = true;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Companion") TObjectPtr<class UBRFootstepComponent> Footsteps;

	UFUNCTION(BlueprintCallable, Category="Backrooms|NPC") void SetMode(EBRCompanionMode NewMode, AActor* Destination = nullptr);
	UFUNCTION(BlueprintPure, Category="Backrooms|NPC") EBRCompanionMode GetMode() const { return Mode; }
	UFUNCTION(BlueprintPure, Category="Backrooms|NPC") bool HasArrived() const { return bArrived; }
	UFUNCTION(BlueprintPure, Category="Backrooms|NPC") bool IsWaitingForPlayer() const { return bHolding; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	UFUNCTION() void HandleTalk(EBRInputSlot Slot, APawn* Pawn);
	UFUNCTION() void HandleReset();
	UFUNCTION() void HandleRestored();
	UFUNCTION() void HandleBeforeSave();
	void OpenDoorAhead(const FVector& Where);
	void Face(const FVector& Where, float DeltaSeconds);

	/** Distance over the floor; a different floor of the building counts as far away */
	float Away(const AActor* Other) const;

	EBRCompanionMode Mode = EBRCompanionMode::Wait;
	TWeakObjectPtr<AActor> Goal;
	/** Door being opened: waits for it, and steps back if it opens towards the companion */
	TWeakObjectPtr<class ABRMover> Door;
	float DoorTime = 0.f;
	FTransform StartTransform;
	float Repath = 0.f, DoorCheck = 0.f;
	FName Id;
	bool bArrived = false;
	bool bHolding = false;
	bool bMoving = false;
	void Sleep(bool bSleep);
	bool bAsleep = false;
};
