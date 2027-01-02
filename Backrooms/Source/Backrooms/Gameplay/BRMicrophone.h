// Directional microphone of the camcorder. A virtual one: it changes how the sounds of the level reach the listener, never uses the microphone of the computer.
// The sounds in front are heard from farther away and louder, the ones at the sides and behind are lowered; each one keeps its place in space.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "BRMicrophone.generated.h"

class USoundAttenuation;
class USoundBase;
class USubmixEffectDynamicsProcessorPreset;
class USubmixEffectSubmixEQPreset;

UCLASS()
class BACKROOMS_API UBRMicrophoneComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	/** Sounds in front behave as if they were this much closer (0.35 = a sound at 10 m is heard as at 3.5 m) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float FrontDistance = 0.28f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float FrontVolume = 2.6f;
	/** Sounds outside the cone */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float RearDistance = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float RearVolume = 0.5f;
	/** Half angle of the cone, and where the lowered part begins; between both it changes little by little */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float FrontAngle = 24.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float RearAngle = 95.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float FadeSeconds = 0.45f;
	/** Compressor: small noises come up, peaks never hurt */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float Threshold = -30.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float Ratio = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Microphone") float MakeUp = 11.f;

	/** Called every frame; bListening = switched on and the camcorder at the eye */
	void Advance(bool bListening, float DeltaSeconds);
	/** 0 normal hearing .. 1 through the microphone */
	UFUNCTION(BlueprintPure, Category="Microphone") float GetAmount() const { return Amount; }
	/** What is really being heard, 0..1, left (0) or right (1) */
	UFUNCTION(BlueprintPure, Category="Microphone") float GetLevel(int32 Channel) const { return Level[Channel ? 1 : 0]; }
	/** For clues: 1 = the player points the microphone straight at this place, 0 = not listening or pointing elsewhere */
	UFUNCTION(BlueprintPure, Category="Microphone") float GetAim(FVector Location) const;

	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Apply();
	void Listen(bool bOn);
	UFUNCTION() void HandleEnvelope(const TArray<float>& Envelope);

	UPROPERTY(Transient) TObjectPtr<USubmixEffectSubmixEQPreset> Tone;
	UPROPERTY(Transient) TObjectPtr<USubmixEffectDynamicsProcessorPreset> Limiter;
	float Amount = 0.f, Raw[2] = { 0.f, 0.f }, Level[2] = { 0.f, 0.f };
	bool bMetering = false, bEffects = false;
};

/** A noise that repeats by itself now and then: steps far away, a knock, a drip. Heard only through distance and direction, so the microphone finds it. */
UCLASS()
class BACKROOMS_API ABRSoundSpot : public AActor
{
	GENERATED_BODY()
public:
	ABRSoundSpot();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") TObjectPtr<USoundBase> Sound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") TObjectPtr<USoundAttenuation> Attenuation;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float Volume = 1.f;
	/** Seconds between one time and the next, chosen at random between both */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") FVector2D Pause = FVector2D(3.0, 6.0);
	/** Times in a row, and seconds between them (a walk, three knocks) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") int32 Repeats = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float Beat = 0.55f;
	/** Quiet while the player is farther than this */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float ActiveRadius = 2600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") bool bPlaying = true;
	UFUNCTION(BlueprintCallable, Category="Sound") void PlayOnce();
	virtual void Tick(float DeltaSeconds) override;
private:
	float Next = 1.f;
	int32 Left = 0;
};
