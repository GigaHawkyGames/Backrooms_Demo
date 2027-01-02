// One actor per level that gives any player pawn all the gameplay systems: input, interaction, inspection,
// phone, camcorder, dialogue, HUD. It does not change the character: just drop BP_PlayerSystems in a map.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRTypes.h"
#include "BRData.h"
#include "BRPlayerSystems.generated.h"

class ABRChore;
class ABRInspectable;
class ABRMover;
class ABRTimeCapsule;
class SBRHud;
class SBRFootageMenu;
class SBRPhoneScreen;
class UBRCamcorderComponent;
class UBRCapsuleView;
class UBRDialogue;
class UBRDialogueComponent;
class UBRHandsComponent;
class UBRInteractableComponent;
class UInputAction;
class UInputMappingContext;
class UPointLightComponent;
class UPostProcessComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
struct FInputActionValue;

UCLASS()
class BACKROOMS_API ABRPlayerSystems : public AActor
{
	GENERATED_BODY()
public:
	ABRPlayerSystems();
	UFUNCTION(BlueprintPure, Category="Backrooms", meta=(WorldContext="Context")) static ABRPlayerSystems* Get(const UObject* Context);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Systems") TObjectPtr<UBRDialogueComponent> Dialogue;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Systems") TObjectPtr<UBRHandsComponent> Hands;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Systems") TObjectPtr<UBRCamcorderComponent> Camcorder;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Systems") TObjectPtr<class UBRMicrophoneComponent> Microphone;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Systems") TObjectPtr<UBRCapsuleView> Capsule;

	// --- Content
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<UBRObjectiveSet> Objectives;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<UBRPhoneData> PhoneData;
	/** Key moments of this map that can be filmed (menu of the camcorder) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<class UBRFilmList> FilmList;
	/** Legs of the player in this map: replaces only the animation blueprint named in LocomotionFor. Empty = the one of the character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TSubclassOf<class UAnimInstance> LocomotionClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TSubclassOf<class UAnimInstance> LocomotionFor;
	/** Item id that enables the camcorder (key V) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") FName CamcorderItem = TEXT("Camcorder");
	/** Night clothes, on the skeleton of the player. The day clothes are the mesh the character has in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<class USkeletalMesh> SleepwearMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<UStaticMesh> PhoneMesh;
	/** Material of the phone screen slot, with a texture parameter called Screen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<UMaterialInterface> PhoneScreenMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") FName PhoneScreenSlot = TEXT("Screen");
	/** Item the player has to pick up before the phone can be used (key P). Empty = always in the pocket */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") FName PhoneItem;
	/** Phone lying in the level until then: it buzzes there */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<class ABRInteractiveActor> PhoneProp;

	/** Post process material that blurs everything behind the inspected object (parameter "Cut" = distance) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<UMaterialInterface> InspectBlurMaterial;

	/** Map or note that can be read at any moment with M, once the player owns it (Item.<Id>) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Content") TObjectPtr<UBRItemData> MapItem;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Systems") TObjectPtr<class UBRFootstepComponent> FootstepSettings;
	// --- Options
	/** Radius of the small ray used when nothing is exactly under the reticle */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Options") float AimAssist = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Options") bool bStartInFirstPerson = true;
	/** Highest thing the character walks onto (cm): pavements, steps. Beds, chairs and tables are obstacles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float StepHeight = 28.f;
	/** Speed while crouched, and height of the body for collisions (standing it is 164 cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float CrouchSpeed = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") float CrouchHeight = 116.f;
	/** Off: crouched while the key is held. On: press once to crouch, once more to stand up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement") bool bCrouchToggle = false;
	/** Debug panel on F6. Only for test levels, never works in Shipping builds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Options") bool bDebugPanel = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Options") float InspectLight = 0.22f;
	/** Phone: distance to the right of the centre, in halves of the screen width, and distance to the eye */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Options") float PhoneRight = 0.42f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Options") float PhoneDistance = 14.5f;

	// --- Input assets (Core/Input)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> SecondaryAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> BackAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> PhoneAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> CamcorderAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> ViewfinderAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> RecordAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> ScrollAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> ObjectivesAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> DebugAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> MapAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> NightAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> CrouchAction;
	/** Keys that exist only while the camcorder is at the eye. They have priority over Mapping: Q, E and F go back to normal when it is lowered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputMappingContext> CamcorderMapping;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> MicrophoneAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> LeanLeftAction;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> LeanRightAction;
	/** Recordings of the camcorder */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> FootageAction;
	/** The look action the character already uses */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input") TObjectPtr<UInputAction> LookAction;

	// --- Sounds
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> PhoneBuzzSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> PhoneKeySound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> PickupSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> PhoneTakeSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> PutDownSound;

	// --- API for events, Blueprints and tests
	/** "[Space] Skip" in the corner, for scenes that can be skipped */
	void ShowSkip(float Seconds) { SkipTime = Seconds; }
	float GetSkipAlpha() const { return FMath::Clamp(SkipTime / 0.5f, 0.f, 1.f); }
	UFUNCTION(BlueprintCallable, Category="Backrooms") void ShowHint(FText Text, float Seconds = 2.6f);
	UFUNCTION(BlueprintCallable, Category="Backrooms") void Fade(bool bToBlack, float Seconds);
	UFUNCTION(BlueprintCallable, Category="Backrooms") void ShowTitle(FText Date, FText Title, float Seconds = 4.f);
	/** Freezes the character (cutscenes, black screen) */
	UFUNCTION(BlueprintCallable, Category="Backrooms") void SetPlayerLocked(bool bLocked) { bLockedByEvent = bLocked; UpdatePawnInput(); }
	/** 1 = closed, 0 = open */
	UFUNCTION(BlueprintCallable, Category="Backrooms") void SetEyelids(float Closed) { Eyelids = FMath::Clamp(Closed, 0.f, 1.f); }
	float GetEyelids() const { return Eyelids; }
	/** The character has several cameras: goes back to the first person one */
	UFUNCTION(BlueprintCallable, Category="Backrooms") void UseFirstPerson();
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsPlayerLocked() const { return bLockedByEvent; }
	UFUNCTION(BlueprintPure, Category="Backrooms") bool HasPhone() const;
	/** Walking around with nothing going on: no view open, no chore, no change of clothes, nobody talking */
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsFree() const;
	UFUNCTION(BlueprintCallable, Category="Backrooms") void BeginInspect(UBRItemData* Item, ABRInspectable* Source);
	UFUNCTION(BlueprintCallable, Category="Backrooms") void BeginPeephole(ABRMover* Door);
	UFUNCTION(BlueprintCallable, Category="Backrooms") void BeginCapsule(ABRTimeCapsule* Tin);
	bool BeginChore(ABRChore* InChore);
	void EndChore(ABRChore* InChore);
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsChoreRunning() const { return Chore.IsValid(); }
	/** 1 = night clothes, 2 = day clothes, 0 = as the character was placed. Saved in the flag Player.Clothes. */
	UFUNCTION(BlueprintCallable, Category="Backrooms") void SetClothes(int32 Which);
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsInSleepwear() const;
	static const FName ClothesFlag;
	UFUNCTION(BlueprintCallable, Category="Backrooms") void PutCamcorderAway();
	void PlayItemSound(const UBRItemData* Item, bool bUp) const;
	/** Leaves inspection, peephole, phone or panel */
	UFUNCTION(BlueprintCallable, Category="Backrooms") void ReturnToGame();
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsBodyShown() const { return HiddenBody.IsEmpty(); }
	UFUNCTION(BlueprintPure, Category="Backrooms") EBRMode GetMode() const { return Mode; }

	// The handlers of the keys. Public so that tests and other input devices can call them.
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressPrimary();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressSecondary();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressBack();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressPhone();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressCamcorder();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressViewfinder();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressRecord();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressObjectives() { ObjectivesTime = 6.f; }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressDebug();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressMap();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressNight();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressMicrophone();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressLeanLeft() { SetLean(false, true); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void ReleaseLeanLeft() { SetLean(false, false); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressLeanRight() { SetLean(true, true); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void ReleaseLeanRight() { SetLean(true, false); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressFootage();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressLeft() { MoveFootage(-1, 0); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressRight() { MoveFootage(1, 0); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressUp();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressDown();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressUpLetter();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressDownLetter();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void PressCrouch() { bWantCrouch = bCrouchToggle ? !bWantCrouch : true; }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void ReleaseCrouch() { if (!bCrouchToggle) bWantCrouch = false; }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void Scroll(float Direction);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Input") void Look(FVector2D Delta);

	// --- Read by the HUD
	UBRInteractableComponent* GetFocus() const { return Focus.Get(); }
	UFUNCTION(BlueprintPure, Category="Backrooms") FString GetPrompt() const;
	UBRItemData* GetInspected() const { return Inspected; }
	const FBRInspectAction* GetInspectAction() const;
	bool IsReading() const { return bReading; }
	bool HasInspectSource() const { return InspectSource != nullptr; }
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsCamcorderEquipped() const;
	/** At the eye, or on its way (right mouse button) */
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsCamcorderRaised() const;
	/** Out of sight: both hands are free */
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsCamcorderStowed() const;
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsViewfinder() const;
	/** Completely upright, also in the pose */
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsStanding() const { return CrouchPose < 0.05f; }
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsNightView() const;
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsRecording() const;
	UFUNCTION(BlueprintPure, Category="Backrooms") bool IsMicrophoneOn() const;
	/** The keys of the camcorder are active (lean, night view, microphone) */
	UFUNCTION(BlueprintPure, Category="Backrooms") bool HasCamcorderKeys() const { return bCamcorderKeys; }
	UFUNCTION(BlueprintPure, Category="Backrooms") float GetZoom() const;
	FText GetHint() const { return HintText; }
	float GetHintAlpha() const { return FMath::Clamp(HintTime / 0.4f, 0.f, 1.f); }
	UFUNCTION(BlueprintPure, Category="Backrooms") float GetFade() const { return FadeAlpha; }
	UFUNCTION(BlueprintPure, Category="Backrooms") float GetTitleAlpha() const;
	/** Both lines of the title card on screen, one per line (also used by the tests) */
	UFUNCTION(BlueprintPure, Category="Backrooms") FString GetTitleShown() const { return (TitleDate.ToString() + TEXT("\n") + TitleText.ToString()).TrimStartAndEnd(); }
	FText TitleDate, TitleText;
	float GetObjectivesAlpha() const { return FMath::Clamp(ObjectivesTime / 0.6f, 0.f, 1.f); }
	float GetPhoneNotice() const { return FMath::Clamp(NoticeTime / 0.5f, 0.f, 1.f); }
	bool IsBuzzing() const { return BuzzTime > 0.f; }
	UFUNCTION(BlueprintCallable, Category="Backrooms") void RestartTests(bool bObjectsOnly);
	/** "Home", "List" or the id of the open conversation */
	UFUNCTION(BlueprintPure, Category="Backrooms") FString GetPhonePage() const;
	/** Page of the menu of recordings, empty when it is closed */
	UFUNCTION(BlueprintPure, Category="Backrooms") FString GetFootagePage() const;
	APawn* GetBoundPawn() const { return BoundPawn.Get(); }
	/** Picture of the phone screen, for tests */
	UFUNCTION(BlueprintPure, Category="Backrooms") UTextureRenderTarget2D* GetPhoneTarget() const { return PhoneTarget; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	void BindPlayer(APawn* Pawn);
	void SetMode(EBRMode NewMode);
	void UpdatePawnInput();
	void UpdateFocus();
	void UpdateView(float DeltaSeconds);
	void UpdateCrouch(float DeltaSeconds);
	/** Post process of the moment: inspection, camcorder */
	void UpdatePicture();
	void UpdateCamcorderKeys();
	void SetLean(bool bRight, bool bHeld);
	void MoveFootage(int32 X, int32 Y);
	void SelectFootage();
	/** While something is looked at closely the own body and hands are not drawn for the player (their shadow stays) */
	void ShowBody(bool bShow);
	void ApplyClothes();
	UFUNCTION() void HandleRestored();
	void TakeInspected();
	void RunInspectAction();
	void OnLook(const FInputActionValue& Value);
	void OnScroll(const FInputActionValue& Value);
	void PlayUI(USoundBase* Sound, float Volume = 1.f) const;
	UFUNCTION() void HandleObjective(FBRObjective Objective, bool bCompleted);
	UFUNCTION() void HandleMessage(FBRPhoneMessage Message);
	UFUNCTION() void HandleReset();

	/** Follows the camera every frame; holds the inspected object, the phone and the camcorder */
	UPROPERTY(VisibleAnywhere, Category="View") TObjectPtr<USceneComponent> ViewRoot;
	UPROPERTY(VisibleAnywhere, Category="View") TObjectPtr<USceneComponent> InspectPivot;
	UPROPERTY(VisibleAnywhere, Category="View") TObjectPtr<USceneComponent> InspectOffset;
	UPROPERTY(VisibleAnywhere, Category="View") TObjectPtr<UStaticMeshComponent> PhoneView;
	UPROPERTY(VisibleAnywhere, Category="View") TObjectPtr<UPointLightComponent> InspectLamp;
	UPROPERTY(VisibleAnywhere, Category="View") TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> InspectBlur;

	UPROPERTY(Transient) TObjectPtr<UBRItemData> Inspected;
	UPROPERTY(Transient) TObjectPtr<ABRInspectable> InspectSource;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> InspectMeshes;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> PhoneTarget;
	TWeakObjectPtr<UBRInteractableComponent> Focus;
	TWeakObjectPtr<APawn> BoundPawn;
	TSharedPtr<SBRHud> Hud;
	TSharedPtr<SBRPhoneScreen> PhoneScreen;
	TSharedPtr<SBRFootageMenu> FootageMenu;
	TSharedPtr<class FWidgetRenderer> PhoneRenderer;
	float PhoneRedraw = 0.f;
	TSharedPtr<SWidget> DebugPanel;

	EBRMode Mode = EBRMode::Normal;
	FQuat InspectRotation = FQuat::Identity;
	FQuat InspectTarget = FQuat::Identity;
	float InspectDistance = 40.f, InspectZoom = 1.f;
	bool bReading = false, bFlipping = false;
	float PhoneRaise = 0.f, PictureState = 0.f;
	TWeakObjectPtr<ABRChore> Chore;
	TArray<TWeakObjectPtr<UPrimitiveComponent>> HiddenBody;
	UPROPERTY(Transient) TObjectPtr<class USkeletalMesh> DayMesh;
	TWeakObjectPtr<class UBRCameraFeel> Feel;
	bool bCamcorderKeys = false;
	bool bLockedByEvent = false, bPawnBlocked = false, bWantCrouch = false;
	/** 0 standing .. 1 crouched, as the body shows it */
	float CrouchPose = 0.f;
	/** Eyes: place of the camera on its parent, and how far the crouched head is from the standing one */
	FVector EyeBase = FVector::ZeroVector, HeadAt = FVector::ZeroVector;
	bool bEyeMoved = false;
	TMap<TWeakObjectPtr<class USpringArmComponent>, float> Booms;
	FText HintText;
	float SkipTime = 0.f, HintTime = 0.f, ObjectivesTime = 0.f, NoticeTime = 0.f, BuzzTime = 0.f;
	float FadeAlpha = 0.f, FadeTarget = 0.f, FadeSpeed = 1.f;
	float Eyelids = 0.f;
	float TitleTime = 0.f, TitleLength = 1.f;
};
