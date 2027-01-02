// Chapter 1 components: smooth heads, character display, footsteps, time capsule, ball.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "BRInteraction.h"
#include "BRInteractiveActors.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BRChapter.generated.h"

class UBRDialogue;
class UAnimSequenceBase;

/**
 * Head and hair as a separate skeletal mesh. Attach it to the body mesh: it follows the pose of the body.
 * When the camera is inside the head (first person, wake up) the player does not see it, but mirrors and the shadow keep it.
 */
UCLASS(ClassGroup="Backrooms", meta=(BlueprintSpawnableComponent))
class BACKROOMS_API UBRHeadComponent : public USkeletalMeshComponent
{
	GENERATED_BODY()
public:
	UBRHeadComponent();
	/** Hidden when the camera is closer than this to the head bone */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Head") float HideDistance = 34.f;
	/** Skin seen in mirrors while the player looks through these eyes: the same textures without the light that goes through the skin. Empty: the normal skin */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Head") TObjectPtr<class UMaterialInterface> MirrorSkinMaterial;
	virtual void OnRegister() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
private:
	TWeakObjectPtr<class USkeletalMesh> LeaderMesh;
	bool bOutOfOwnSight = false;
	void MirrorSkin(bool bOn);
	UPROPERTY(Transient) TMap<int32, TObjectPtr<class UMaterialInterface>> Skin;
};

/** Character on show: standing, breathing. E turns it 90 degrees. Only for test levels. */
UCLASS()
class BACKROOMS_API ABRCharacterDisplay : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRCharacterDisplay();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Display") TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Display") TObjectPtr<UBRHeadComponent> Head;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") TObjectPtr<UAnimSequenceBase> Anim;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Display") bool bCanTurn = true;
	virtual void Tick(float DeltaSeconds) override;
protected:
	virtual void BeginPlay() override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override { SetState((State + 1) % 4); }
	virtual void ApplyState(bool bInstant) override;
	float Yaw = 0.f, BaseYaw = 0.f;
};

USTRUCT(BlueprintType)
struct FBRStepSounds
{
	GENERATED_BODY()
	/** One is picked at random for each step, never the same twice in a row */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TArray<TObjectPtr<USoundBase>> Sounds;
};

/** Steps of any character, at the moment the foot touches the floor (read from the pose). The sound comes from the name of the floor material and from what the feet wear. */
UCLASS(ClassGroup="Backrooms", meta=(BlueprintSpawnableComponent))
class BACKROOMS_API UBRFootstepComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UBRFootstepComponent();
	/** Part of the material name -> surface ("Parquet" -> Wood). The first match wins, Default is used when none matches. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TMap<FName, FName> Materials;
	/** Surface -> sound (a Sound Cue with its own variations) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TMap<FName, TObjectPtr<USoundBase>> Shoes;
	/** The same without shoes. A surface that is missing here uses the one of the shoes, quieter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TMap<FName, TObjectPtr<USoundBase>> BarefootSounds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") FName DefaultSurface = TEXT("Concrete");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") bool bBarefoot = false;
	/** Clothes brushing, heard now and then */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TObjectPtr<USoundBase> ClothSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") float ClothVolume = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TObjectPtr<USoundAttenuation> Attenuation;
	/** Distance between two steps, walking and running. Only for characters without the bones foot_l, ball_l... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") float WalkStride = 68.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") float RunStride = 125.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") float Volume = 0.35f;
	/** Balance between surfaces (surface -> factor). A surface that is missing here counts as 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") TMap<FName, float> SurfaceVolume;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") float BarefootVolume = 0.85f;
	/** Crouched: careful steps */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Footsteps") float CrouchVolume = 0.45f;
	UFUNCTION(BlueprintPure, Category="Footsteps") int32 GetSteps() const { return Steps; }
	UFUNCTION(BlueprintPure, Category="Footsteps") FName GetLastSurface() const { return LastSurface; }
	/** Height of the foot (cm) when the last step sounded: 0 = exactly on the floor */
	UFUNCTION(BlueprintPure, Category="Footsteps") float GetLastHeight() const { return LastHeight; }
	/** For the tests: time, foot (0 left, 1 right, -1 unknown) and height of the last steps */
	UFUNCTION(BlueprintPure, Category="Footsteps") TArray<FVector> GetHistory() const { return History; }
	/** Contacts that were not steps */
	UFUNCTION(BlueprintPure, Category="Footsteps") int32 GetIgnored() const { return Ignored; }
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
private:
	void Step(const class ACharacter* C, FVector Foot, float Speed, bool bLanded);
	/** Lowest point of a foot above the floor, in the pose of this frame. False: no such bones */
	bool FootHeight(const USkeletalMeshComponent* M, int32 Side, float& Height, FVector& World);
	struct FFoot { int32 Ankle = -1, Ball = -1; FVector Heel, Toe; bool bDown = true; float Last = 0.f, Swing = 0.f; FVector Ankle0 = FVector::ZeroVector; };
	FFoot Feet[2];
	TWeakObjectPtr<class USkeletalMesh> Cached;
	float Travelled = 0.f, Since = 0.f, LastHeight = 0.f, Frozen = 0.f;
	int32 LastSide = -1, HeardSide = -1, Ignored = 0;
	FVector2D HeardDir = FVector2D::ZeroVector;
	TArray<FVector> History;
	bool bWasFalling = false;
	int32 Steps = 0;
	FName LastSurface;
};

UENUM(BlueprintType)
enum class EBRCapsuleState : uint8 { Buried, Closed, Open, Kept, Offered, Reburied };

/**
 * Prototype of the time capsule (still to be approved). Dig out -> examine -> open -> look at the things inside, one by one -> decide.
 * The decision is a dialogue with choices, so texts and consequences are data; it answers with the three events below.
 */
UCLASS()
class BACKROOMS_API ABRTimeCapsule : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRTimeCapsule();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<USceneComponent> Tin;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<UStaticMeshComponent> Box;
	/** Pivot in the middle of the lid */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<UStaticMeshComponent> Lid;
	/** Earth over the box, only while it is buried */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<UStaticMeshComponent> Mound;
	/** Open hole, once it was dug */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<UStaticMeshComponent> Hole;
	/** Where the box rests after digging, relative to the actor */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FTransform OutTransform = FTransform(FRotator(0, 14, 0), FVector(38, 0, 0));
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FTransform BuriedTransform = FTransform(FRotator(5, 0, -4), FVector(0, 0, -7));
	/** Closed and open place of the lid, relative to the box */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FTransform LidClosed;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FTransform LidOpen;
	/** The closed box, for the 3D inspection */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<UBRItemData> Item;
	/** Things inside. They follow the box and only react when it is open. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Capsule") TArray<TObjectPtr<AActor>> Contents;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") TObjectPtr<UBRDialogue> DecisionDialogue;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FName KeepEvent = TEXT("Capsule.Keep");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FName OfferEvent = TEXT("Capsule.Offer");
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FName ReburyEvent = TEXT("Capsule.Rebury");
	/** Story variable with the single destination: 1 kept, 2 offered, 3 reburied */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Capsule") FName DestinationFlag = TEXT("Capsule.Destination");
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> DigSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> LidSound;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> CloseSound;

	/** The box is in the hands of the player (inspection): not seen in the ground */
	void SetHeld(bool b);
	/** Only the inspection opens and closes it */
	void SetLid(bool bOpen);
	UFUNCTION(BlueprintPure, Category="Capsule") EBRCapsuleState GetCapsuleState() const { return EBRCapsuleState(State); }
	virtual void Tick(float DeltaSeconds) override;
	virtual void OnConstruction(const FTransform& T) override;
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	UFUNCTION() void HandleEvent(FName Name);
	void Place();
	bool bHeld = false;
	float Out = 0.f, LidAlpha = 0.f;
};

/** Ball pushed by walking into it. E = kick. */
UCLASS()
class BACKROOMS_API ABRBall : public ABRInteractiveActor
{
	GENERATED_BODY()
public:
	ABRBall();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Ball") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Ball") TObjectPtr<class USphereComponent> Touch;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ball") float KickSpeed = 620.f;
	/** Speed given by walking into it, on top of the speed of the player */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ball") float PushSpeed = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ball") FName KickedEvent;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> KickSound;
	/** Ball against the ground or a wall, louder the harder it hits */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> BounceSound;
	virtual void Tick(float DeltaSeconds) override;
protected:
	virtual void BeginPlay() override;
	virtual void Use(EBRInputSlot Slot, APawn* Pawn) override;
	virtual void ApplyState(bool bInstant) override;
	void Hit(const FVector& Velocity);
	UFUNCTION() void Bounced(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, FVector Impulse, const FHitResult& Result);
	float LastBounce = -1.f;
	FTransform Home;
	float Cooldown = 0.f;
};

/** Set-up of characters from editor scripts. Does nothing in the packaged game. */
UCLASS()
class BACKROOMS_API UBRCharacterTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Animations keep the proportions of each character: pelvis scaled, all other bones from the mesh. Also makes the animations of Source play on it. */
	UFUNCTION(BlueprintCallable, Category="Backrooms|Editor") static bool PrepareSkeleton(class USkeleton* Skeleton, class USkeleton* Source, FName Pelvis = TEXT("pelvis"));
	/** Screen size of each LOD. Returns the number of LODs changed. */
	/** Builds a Sound Cue: one of the waves at random, never the same twice in a row, with small changes of pitch and volume. One wave = always that one. */
	UFUNCTION(BlueprintCallable, Category="Backrooms|Editor") static bool BuildCue(class USoundCue* Cue, const TArray<class USoundWave*>& Waves, float Volume = 1.f, float PitchChange = 0.04f, float VolumeChange = 0.12f);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Editor") static int32 SetScreenSizes(class USkeletalMesh* Mesh, const TArray<float>& Sizes);
};
