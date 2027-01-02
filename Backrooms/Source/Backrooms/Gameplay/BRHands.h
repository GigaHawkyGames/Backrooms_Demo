// First person hands: moves the arms of the player's OWN body (so sleeves and shadows are always right) with IK, on top of any animation.
// The movements are data (UBRHandAnim): keys for the props and for each hand. Skeleton, meshes and animation blueprints are not touched.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Engine/DataAsset.h"
#include "BRWater.h"
#include "BRHands.generated.h"

class UAudioComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/** Rest = wherever the body animation has the hand, View = camera, Actor = object being used, Tool = second actor (watering can), Prop = another prop of the same animation */
UENUM(BlueprintType)
enum class EBRHandSpace : uint8 { Rest, View, Actor, Tool, Prop };

/** Bend of each joint in degrees */
USTRUCT(BlueprintType)
struct FBRFingers
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") float Thumb = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") float Index = 16.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") float Middle = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") float Ring = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") float Pinky = 22.f;
	/** Thumb turned towards the palm (grip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") float ThumbIn = 0.f;
	/** Exact grip, measured on the object: 15 rotation vectors in degrees (thumb, index, middle, ring, pinky x 3 joints) in the space of the palm. Empty = the six values above */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hand") TArray<FVector> Joints;

	bool IsExact() const { return Joints.Num() == 15; }
	/** The six values written as 15 joints */
	void Expand(bool bRight, FVector (&Out)[15]) const;
	/** Extra bend of one finger (0 = thumb) */
	void AddBend(int32 Finger, float Degrees, bool bRight);
	static FBRFingers Mix(const FBRFingers& A, const FBRFingers& B, float S, bool bRight);
};

/** Position = middle of the palm; rotation: X = where the fingers point, Z = back of the hand. The same for both hands. */
USTRUCT(BlueprintType)
struct FBRHandKey
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Key") float Time = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Key") EBRHandSpace Space = EBRHandSpace::Rest;
	/** Index of the prop, for Space = Prop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Key") int32 Prop = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Key") FTransform At;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Key") FBRFingers Fingers;
};

USTRUCT(BlueprintType)
struct FBRHandProp
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop") TObjectPtr<UStaticMesh> Mesh;
	/** Seen between these two moments. To = 0: until the end */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop") float From = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop") float To = 0.f;
	/** Fingers of the keys are ignored. Space = Prop only for props placed before this one in the list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Prop") TArray<FBRHandKey> Keys;
};

USTRUCT(BlueprintType)
struct FBRHandSound
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float Time = 0.f;
	/** Later than Time = loop, faded out at this moment */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float End = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") TObjectPtr<USoundBase> Sound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") float Volume = 1.f;
	/** The prop it comes from. -1 = the head of the player (chewing, clothes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Sound") int32 Prop = -1;
};

USTRUCT(BlueprintType)
struct FBRLookKey
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") float Time = 0.f;
	/** Point the player looks at, relative to the object */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Look") FVector Point = FVector::ZeroVector;
};

UCLASS(BlueprintType)
class BACKROOMS_API UBRHandAnim : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") float Duration = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") TArray<FBRHandProp> Props;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") TArray<FBRHandKey> Left;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") TArray<FBRHandKey> Right;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") TArray<FBRLookKey> Look;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") TArray<FBRHandSound> Sounds;
	/** From here on the action counts as done, even if it is interrupted. 0 = only at the end */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") float DoneAt = 0.f;
	/** 0 = elbow hanging, 1 = lifted to the side (pouring) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") float Elbow = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Animation") FBRPour Water;
};

UCLASS()
class BACKROOMS_API UBRHandsComponent : public USceneComponent
{
	GENERATED_BODY()
public:
	/** What one hand has to do in this frame. Weight 0 = nothing */
	struct FTarget { FTransform Palm; FBRFingers Fingers; float Weight = 0.f, Elbow = 0.f; };

	void Play(UBRHandAnim* Anim, AActor* Object, AActor* Tool, USoundAttenuation* Attenuation);
	void Stop();
	UFUNCTION(BlueprintPure, Category="Hands") bool IsPlaying() const { return Current != nullptr; }
	UFUNCTION(BlueprintPure, Category="Hands") float GetTime() const { return Time; }
	bool IsDone() const { return Current && Current->DoneAt > 0.f && Time >= Current->DoneAt; }
	/** World point the player looks at */
	bool GetLook(FVector& Point) const;

	/** Asks for one hand in this frame (camcorder). An animation being played wins. */
	void Request(bool bRight, const FTarget& Target) { Wanted[bRight ? 1 : 0] = Target; }
	/** Where the body animation has the palm now */
	FTransform GetRestPalm(bool bRight) const { return Rest[bRight ? 1 : 0]; }

	/** Degrees the back bends to the side (camcorder); positive = right */
	void SetLean(float Degrees) { Lean = Degrees; }
	/** A second mesh that copies the finished pose, with the right arm out of the way and, if asked, also the left one */
	void Mirror(USkeletalMeshComponent* Copy, bool bLeftArm) { Twin = Copy; bTwinLeft = bLeftArm; }

	/** Called once per frame, when camera and body are final */
	void Update(USkeletalMeshComponent* Body, const FTransform& View, float DeltaSeconds);
	/** Largest distance (cm) the arms did not reach in the last frame; for the tests */
	/** The head bone of the finished pose (previous image), in the space of the body: follows the crouch and the lean */
	FVector GetHead() const { return HeadAt; }
	bool HasHead() const { return Head >= 0 && !HeadAt.IsZero(); }
	UFUNCTION(BlueprintPure, Category="Hands") float GetMissedReach() const { return Missed; }
	UFUNCTION(BlueprintPure, Category="Hands") UBRPourComponent* GetWater() const { return Water; }

private:
	struct FArm { int32 Clavicle = -1, Upper = -1, Lower = -1, Hand = -1; int32 Finger[5][3]; FQuat Palm = FQuat::Identity; float PalmOffset = 6.f; bool bOk = false; };
	void Cache(USkeletalMesh* Mesh);
	/** Bends the back, with everything above it */
	void Bend(TArray<FTransform>& Pose, const FReferenceSkeleton& Ref, const FTransform& BodyWorld) const;
	FTransform Resolve(const FBRHandKey& Key, bool bRight, bool bHand, const TArray<FTransform>& PropsNow) const;
	void Sample(const TArray<FBRHandKey>& Keys, bool bRight, bool bHand, const TArray<FTransform>& PropsNow, FTransform& Out, FBRFingers& Fingers, float& Weight) const;
	void Solve(TArray<FTransform>& Pose, const FReferenceSkeleton& Ref, const FArm& Arm, bool bRight, const FTarget& T, const FTransform& BodyWorld);

	UPROPERTY(Transient) TObjectPtr<UBRHandAnim> Current;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PropMeshes;
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Loops;
	UPROPERTY(Transient) TObjectPtr<UBRPourComponent> Water;
	UPROPERTY(Transient) TObjectPtr<USoundAttenuation> SoundAttenuation;
	TWeakObjectPtr<AActor> Object, Tool;
	TWeakObjectPtr<USkeletalMesh> Cached;
	TWeakObjectPtr<USkeletalMeshComponent> Twin;
	/** Vertebrae, and the pose before and after bending: a pose that was not evaluated again must not be bent twice */
	int32 Back[3] = { -1, -1, -1 }, Head = -1;
	FVector HeadAt = FVector::ZeroVector;
	TArray<FTransform> Straight, Bent;
	float Lean = 0.f;
	bool bTwinLeft = true;
	FArm Arms[2];
	FTarget Wanted[2];
	FTransform Rest[2];
	FTransform ViewNow;
	TBitArray<> Played;
	float Time = 0.f, Missed = 0.f;
};
