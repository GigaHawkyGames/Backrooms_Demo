// Looks of the image (colour, contrast, grain...) on top of the four times of the day. For evaluation: one key goes through them.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/Scene.h"
#include "BRLook.generated.h"

USTRUCT(BlueprintType)
struct FBRLook
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") FString Name;
	/** Only the ticked values change the image. Leave out the ones BP_EnvironmentController uses (exposure, global saturation and contrast), or the times of the day lose theirs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") FPostProcessSettings Settings;
};

/**
 * Place one in the map. Look 0 is always the image without changes.
 * By itself it uses the look of the time of the day (BP_EnvironmentController) outside and InteriorLook under a roof, going slowly from one to the other.
 * The test key shows every look by hand and then goes back to automatic.
 */
UCLASS()
class BACKROOMS_API ABRLookDirector : public AActor
{
	GENERATED_BODY()
public:
	ABRLookDirector();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Look") TObjectPtr<class UPostProcessComponent> Post;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") TArray<FBRLook> Looks;
	/** 0 = none, 1 = the first of the list */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") int32 Active = 0;
	/** Test key. It does nothing in a shipping build */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") bool bTestKey = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") FKey NextKey;

	/** Chosen by the place and the time of the day */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look|Automatic") bool bAutomatic = false;
	/** Part of the name of the preset of the environment (Morning, Afternoon, Dusk, Night) -> look */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look|Automatic") TMap<FString, int32> LookOfPreset;
	/** Inside houses and buildings, at any time. 0 = the same as outside */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look|Automatic") int32 InteriorLook = 0;
	/** Seconds from one look to the other */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look|Automatic") float BlendTime = 1.6f;
	UFUNCTION(BlueprintPure, Category="Look") bool IsInterior() const { return bInterior; }
	/** 0..1, how much of a look is on the screen now */
	UFUNCTION(BlueprintPure, Category="Look") float GetWeight(int32 Index) const { return Weights.IsValidIndex(Index - 1) ? Weights[Index - 1] : 0.f; }

	/** Changes at once */
	UFUNCTION(BlueprintCallable, Category="Look") void SetLook(int32 Index);
	UFUNCTION(BlueprintCallable, Category="Look") void NextLook();
	UFUNCTION(BlueprintPure, Category="Look") FString GetLookName() const { return Looks.IsValidIndex(Active - 1) ? Looks[Active - 1].Name : TEXT("None"); }

	virtual void OnConstruction(const FTransform& Transform) override;
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** Look for the current place and time */
	int32 Wanted() const;
	/** Is there a roof over this point? Several rays: a balcony, a door frame or a tree is not a room */
	bool UnderRoof(const FVector& From) const;
	void Apply();
	UPROPERTY(Transient) TArray<TObjectPtr<class UPostProcessComponent>> LookLayers;
	TArray<float> Weights;
	TWeakObjectPtr<AActor> Environment;
	bool bInterior = false, bByHand = false, bStarted = false;
	int32 Votes = 0;
	float NextLookAt = 0.f;
};
