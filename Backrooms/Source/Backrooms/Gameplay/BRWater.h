// Water of the watering can: drops out of the holes of the rose, with real gravity, and small splashes on the soil.
#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "BRWater.generated.h"

/** Where the water of an animation comes out */
USTRUCT(BlueprintType)
struct FBRPour
{
	GENERATED_BODY()
	/** Index of the prop (watering can). -1 = no water */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") int32 Prop = -1;
	/** Middle of the rose, and where it faces, relative to the prop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") FVector Rose = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") FVector Facing = FVector::ForwardVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") float RoseRadius = 2.2f;
	/** A point of the water surface inside the can: it only runs while the rose is below it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") FVector Level = FVector(0, 0, 12);
	/** Height of the soil and radius of the pot, relative to the object being used */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") float Soil = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") float PotRadius = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") TObjectPtr<UStaticMesh> Drop;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") TObjectPtr<class USoundBase> Sound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Water") float Volume = 0.7f;
};

UCLASS()
class BACKROOMS_API UBRPourComponent : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()
public:
	UBRPourComponent();
	void Begin(const FBRPour& InPour, const FTransform& InObject, class USoundAttenuation* Attenuation);
	/** Can in the world. bAlive false: no new drops, the ones in the air finish their way */
	void Advance(const FTransform& Can, bool bAlive, float DeltaSeconds);
	UFUNCTION(BlueprintPure, Category="Water") float GetFlow() const { return Flow; }
	UFUNCTION(BlueprintPure, Category="Water") int32 GetDropsInAir() const { return Alive; }
	UFUNCTION(BlueprintPure, Category="Water") int32 GetSplashes() const { return Splashes; }
	/** Drops that missed the pot */
	UFUNCTION(BlueprintPure, Category="Water") int32 GetMissed() const { return Missed; }
private:
	void Step(const FTransform& Can, bool bAlive, float Dt);
	struct FDrop { FVector P, V; float Life = 0.f, Size = 0.f; bool bSplash = false; };
	FBRPour Pour;
	FTransform Object, Last;
	TArray<FDrop> Drops;
	TArray<FTransform> Places;
	float Flow = 0.f, Due = 0.f;
	int32 Alive = 0, Splashes = 0, Missed = 0, Next = 0;
	bool bHasLast = false;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> Voice;
	UPROPERTY(Transient) TObjectPtr<class USoundAttenuation> Fade;
};
