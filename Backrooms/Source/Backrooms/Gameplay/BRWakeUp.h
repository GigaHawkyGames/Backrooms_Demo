#pragma once

#include "CoreMinimal.h"
#include "BRInteraction.h"
#include "BRWakeUp.generated.h"

class UAnimSequenceBase;
class UAudioComponent;
class UCameraComponent;
class USkeletalMeshComponent;

/** Alarm clock: rings until the player turns it off. State: 0 = as placed, 1 = ringing, 2 = turned off. */
UCLASS()
class BACKROOMS_API ABRAlarmClock : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRAlarmClock();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alarm") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Alarm") TObjectPtr<UAudioComponent> Ring;
	/** Looping sound */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> RingSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> OffSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Alarm") bool bRingOnStart = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Alarm") FName OffEvent = TEXT("Alarm.Off");
	/** Material slot with the digits (parameters D1..D4, Dots). They show the time of the story. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Alarm") FName DisplaySlot = TEXT("Display");

	UFUNCTION(BlueprintCallable, Category="Alarm") void StartRinging() { SetState(1); }
	UFUNCTION(BlueprintPure, Category="Alarm") bool IsRinging() const { return State == 1 || (State == 0 && bRingOnStart); }
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	void ShowTime();
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Display;
};

USTRUCT(BlueprintType)
struct FBRTimedSound
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float Time = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") TObjectPtr<USoundBase> Sound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float Volume = 1.f;
};

/**
 * Plays an animation on the player's own body in first person and gives the control back at the end.
 * The actor marks the place on the floor where the character ends up standing (arrow = where it looks).
 */
UCLASS()
class BACKROOMS_API ABRWakeUp : public AActor
{
	GENERATED_BODY()
public:
	ABRWakeUp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Wake up") TObjectPtr<USkeletalMeshComponent> Blanket;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Wake up") TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") TObjectPtr<UAnimSequenceBase> BodyAnim;
	/** In the night clothes of BP_PlayerSystems. The wardrobe changes them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") bool bSleepwear = true;
	/** Same length as BodyAnim */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") TObjectPtr<UAnimSequenceBase> BlanketAnim;
	/** Eye position and view direction, relative to the head bone */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") FTransform CameraOffset;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") FName HeadBone = TEXT("head");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") float PlayRate = 1.f;
	/** Seconds to go from the animation camera to the player's camera; the control is already back */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") float CameraBlend = 0.3f;
	/** X = seconds, Y = eyes closed (1) or open (0) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") TArray<FVector2D> Eyelids;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") TArray<FBRTimedSound> Sounds;
	/** Starts ringing together with the animation */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Wake up") TSoftObjectPtr<ABRAlarmClock> Alarm;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Wake up") FName FinishedEvent = TEXT("WakeUp.Finished");

	/** Can be called again at any time: starts from the beginning */
	UFUNCTION(BlueprintCallable, Category="Wake up") void Play();
	/** Ends now and gives the control back */
	UFUNCTION(BlueprintCallable, Category="Wake up") void Finish(bool bRaiseEvent = true);
	/** Same end as the whole animation, without the rest of it. Key: Space */
	UFUNCTION(BlueprintCallable, Category="Wake up") void Skip();
	UFUNCTION(BlueprintPure, Category="Wake up") bool IsPlaying() const { return bPlaying; }
	UFUNCTION(BlueprintPure, Category="Wake up") float GetTime() const;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void UpdateCamera();
	void ShowOpenBed();
	UFUNCTION() void HandleReset();

	TWeakObjectPtr<class ACharacter> Body;
	UPROPERTY(Transient) TSubclassOf<class UAnimInstance> SavedAnimClass;
	int32 NextSound = 0;
	bool bPlaying = false;
};
