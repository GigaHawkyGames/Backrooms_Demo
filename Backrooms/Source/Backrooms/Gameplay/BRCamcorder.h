// The camcorder in the hands of the player: equip, open the screen, raise to the eye, zoom, record, night view, lean, put away. All poses are data of this component.
// The movement of the picture is in BRCameraFeel, the microphone in BRMicrophone, the drawing on the screen in BRHud (SBRViewfinder).
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BRHands.h"
#include "BRCamcorder.generated.h"

class ABRPlayerSystems;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneCaptureComponent2D;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
struct FPostProcessSettings;

UCLASS()
class BACKROOMS_API UBRCamcorderComponent : public USceneComponent
{
	GENERATED_BODY()
public:
	UBRCamcorderComponent();

	// --- Look. Mesh axes: X = lens, Z = up; origin in the middle of the body
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UStaticMesh> BodyMesh;
	/** Folding screen, pivot on the hinge */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UStaticMesh> ScreenMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") FTransform ScreenClosed;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") FTransform ScreenOpen;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") FVector Lens = FVector(8, 0, 1);
	/** Unlit material with the textures "Screen" and "Overlay", on the slot LCD */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UMaterialInterface> ScreenMaterial;
	/** Small screen while the recordings are seen: the picture as it is. Parameter: Screen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UMaterialInterface> PlaybackMaterial;
	/** Post process of the picture: noise in the dark, night view (parameters Night, Range, Noise) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UMaterialInterface> PictureMaterial;
	/** Lamp of the camcorder. 0 = no lamp */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder|Lamp") float LightLumens = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder|Lamp") float LightReach = 1050.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder|Lamp") float LightInner = 18.7f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder|Lamp") float LightOuter = 45.f;
	/** The lamp that the character of the template carries on the head is switched off */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder|Lamp") bool bNoHeadLamp = true;
	/** Off: only the right hand holds the camera at the eye and the left one moves with the body */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") bool bTwoHands = false;
	/** How much the camera in the hand follows the look upwards, 0..1 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float FollowUp = 0.96f;
	/** Reach of the infrared lamp in cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float NightRange = 850.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float MaxZoom = 6.f;
	/** Post process that brings the small screen of the camcorder to the whole view (parameters Rect, Amount) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UMaterialInterface> ThroughMaterial;
	/** Middle of the open screen, in the space of the body, and its size (width, height) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") FVector ScreenCentre = FVector(2.79, -6.35, -1.55);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") FVector2D ScreenSize = FVector2D(5.54, 3.11);
	/** Pictures per second of the small screen while it is held low */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float ScreenRate = 15.f;

	// --- Poses, relative to the view
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Away = FTransform(FRotator(-30, -35, 25), FVector(22, 22, -46));
	/** Carried in the hand while it is not being used */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Low = FTransform(FRotator(-7, -9, 9), FVector(34, 14.5, -17.5));
	/** On the way from Low to the eye */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Held = FTransform(FRotator(3, -4, 0), FVector(36, 9, -11));
	/** Added to Low while running and while crouched */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform RunExtra = FTransform(FRotator(-16, -6, 10), FVector(-5, 2.5, -6));
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform CrouchExtra = FTransform(FRotator(5, -3, -3), FVector(-3, -1.5, 1.5));
	/** Distance from the eye to the small screen: at the end of the movement, and as the others see it (shadow, camera behind) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float EyeDistance = 5.6f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float FaceDistance = 15.f;
	/** Where the eyes are, from the head bone, cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float EyesAboveHead = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float EyesAheadHead = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float RaiseSeconds = 0.46f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float LowerSeconds = 0.42f;
	// --- Looking at the recordings: lowered from the eye, held in front of the chest, and then the small screen comes closer
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Review = FTransform(FRotator(2, -5, 3), FVector(27, 6.6, -2.2));
	/** Seconds from low to the chest, there, and from the chest to the eyes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float ReviewRise = 0.55f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float ReviewStay = 0.32f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float ReviewClose = 0.42f;
	/** Part of the width of the view that the small screen takes at the end */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float ReviewFill = 0.92f;
	/** Degrees the head goes down */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") float ReviewNod = 9.f;
	/** Hands relative to the camcorder / to its screen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform RightGrip;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FBRFingers RightFingers;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform LeftOnScreen;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FBRFingers LeftScreenFingers;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform LeftSupport;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FBRFingers LeftSupportFingers;

	// --- Leaning, with the camcorder at the eye
	/** Degrees the picture turns */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lean") float LeanAngle = 9.f;
	/** Centimetres to the side, and down */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lean") float LeanOffset = 34.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lean") float LeanDrop = 5.f;
	/** Degrees the back bends, for the shadow and the camera behind */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lean") float LeanBody = 24.f;
	/** Speed when leaning and when coming back: bigger = faster */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lean") float LeanInSpeed = 6.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Lean") float LeanOutSpeed = 7.5f;

	// --- Movement of the picture
	/** Size of every movement of the hands. 0 = on a tripod */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float Handheld = 1.f;
	/** Part of it that the camcorder removes by itself */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float Stabilizer = 0.4f;
	/** How much the picture stays behind when turning */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float Inertia = 0.36f;
	/** The lens sees a little less than the eyes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float LensCrop = 1.15f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float Grain = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float Vignette = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Picture") float Exposure = 1.04f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> TakeSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> AwaySound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ScreenSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ButtonSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> RecordSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ZoomSound;

	void SetEquipped(bool b);
	void SetRaised(bool b);
	/** The button of the player. What is recorded is in UBRFootageSubsystem */
	void ToggleRecord();
	void SetRecording(bool b);
	/** Menu of the recordings on the small screen. When it ends, the camcorder goes back to where it was */
	void SetReview(bool b, TSharedPtr<class SBRFootageMenu> InMenu = nullptr);
	bool IsReviewing() const { return bReview; }
	/** 0..1: how close the small screen is, and how much of the way to the chest is done */
	UFUNCTION(BlueprintPure, Category="Camcorder") float GetReviewClose() const;
	float GetReviewRise() const;
	/** Field of view that makes the small screen fill the view */
	float GetReviewFOV() const { return FMath::RadiansToDegrees(2.f * FMath::Atan(ScreenSize.X * 0.5f / FMath::Max(ReviewFill, 0.1f) / EyeDistance / FMath::Max(Widen, 0.1f))); }
	void ToggleNight();
	void ToggleMicrophone();
	/** Keys being held: -1 left, 1 right, 0 none or both */
	void SetLeanKey(bool bRight, bool bHeld) { bLeanKey[bRight ? 1 : 0] = bHeld; }
	void ZoomBy(float Direction);
	void Reset();
	/** Out of sight at once, without the movement of putting it down (the hands are not seen either). It comes back as when it is taken. */
	void Stow() { Equip = Eye = 0.f; bFullscreen = false; }

	bool IsEquipped() const { return bEquipped; }
	bool IsRaised() const { return bRaised; }
	/** The eye is on the camera: its picture fills the view */
	bool IsFullscreen() const { return bFullscreen; }
	bool IsRecording() const { return bRecording; }
	bool IsNight() const { return bNight; }
	float GetZoom() const { return Zoom; }
	/** 1 right after touching the zoom, then fades */
	float GetZoomBar() const { return FMath::Clamp(ZoomShown, 0.f, 1.f); }
	float GetRecordTime() const { return RecordTime; }
	bool IsMicrophoneOn() const { return bMicrophone; }
	/** Seen through the eyes of the character (it also has cameras behind it) */
	bool IsFirstPerson() const { return bFirstPerson; }
	/** 0 low in the hand .. 1 at the eye */
	UFUNCTION(BlueprintPure, Category="Camcorder") float GetEye() const { return Eye; }
	/** Field of view of the picture, with the zoom */
	float GetPictureFOV() const { return FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(BaseFOV * 0.5f)) / (Zoom * LensCrop))); }
	/** The same, as it is really drawn: the engine keeps the height of the view, so the width depends on the shape of the window */
	float GetDrawnFOV() const { return FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(GetPictureFOV() * 0.5f)) * Widen)); }
	/** Lamp of the camcorder, next to the lens: it lights what the camera points at. The infrared of the night view turns it off */
	UPROPERTY(Transient) TObjectPtr<class USpotLightComponent> Light;
	float LightNow = 0.f;
	/** Out of the picture of the small screen for as long as it is seen from the eyes */
	TArray<TWeakObjectPtr<UPrimitiveComponent>> LeftOut, Shaded;
	void LeaveOut(APawn* Pawn, bool bOut);
	TWeakObjectPtr<const AActor> Lamped;
	FQuat LightAim = FQuat::Identity;
	void UpdateLight(const FTransform& View, const FTransform& World, APawn* Pawn, float Dt);
	/** Images still to draw without trusting what was hidden before: the camcorder itself covered the view until this moment */
	TSharedPtr<class FBRFreshView, ESPMode::ThreadSafe> Fresh;
	/** Images of the small screen drawn while it is still closed, so that every shader is ready before it is seen */
	int32 Warm = 0;
	/** The small screen gets the bounced light too. Without it, dark rooms look blue and too bright there */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") bool bScreenBounce = true;
	float Widen = 1.f;
	/** -1 left .. 1 right */
	UFUNCTION(BlueprintPure, Category="Camcorder") float GetLean() const { return Lean; }
	float GetLeanWanted() const;
	void UpdateLean(float DeltaSeconds, float Room);
	/** Seconds since the picture filled the view */
	float GetSeenTime() const { return SeenTime; }
	int32 GetTimesRaised() const { return TimesRaised; }
	/** Where the camcorder is, for the tests: right palm against its grip (cm) */
	UFUNCTION(BlueprintPure, Category="Camcorder") FTransform GetBodyTransform() const;
	/** Field of view of the eyes, without the camcorder */
	float BaseFOV = 90.f;
	/** Out of sight, or not owned */
	bool IsStowed() const { return Equip <= 0.02f; }
	/** Free of any movement */
	UFUNCTION(BlueprintPure, Category="Camcorder") bool IsSettled() const;
	UFUNCTION(BlueprintPure, Category="Camcorder") UTextureRenderTarget2D* GetPicture() const { return Picture; }

	/** Fills the settings of the full screen picture, or of the last moment before it. False = nothing to do */
	bool ApplyPicture(FPostProcessSettings& S);

	void Setup(ABRPlayerSystems* InSystems);
	/** bHidden: something else needs the hands (phone, inspection, chores) */
	void Update(UBRHandsComponent* Hands, const FTransform& View, APawn* Pawn, bool bInFirstPerson, bool bHidden, float DeltaSeconds);

private:
	void PlayAt(USoundBase* Sound, float Volume = 1.f) const;
	void Picturise(UMaterialInstanceDynamic* M, float Noise) const;
	/** The body the player sees below: the same one, without the arms that hold the camcorder in front of the face. The complete one gives the shadow. */
	void UpdateOwnBody(UBRHandsComponent* Hands, APawn* Pawn, bool bShow, bool bLeftArm);

	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Screen;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> Capture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Picture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Overlay;
	/** The menu, and an empty layer to go over it */
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> MenuPicture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Nothing;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Lcd;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Playback;
	int32 LcdSlot = 0;
	TSharedPtr<class SBRFootageMenu> Menu;
	bool bReview = false, bBackToEye = false, bLcdMenu = false;
	float ReviewTime = 0.f;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> EyeLook;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ScreenLook;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Through;
	UPROPERTY(Transient) TObjectPtr<class USkeletalMeshComponent> OwnBody;
	TWeakObjectPtr<class USkeletalMeshComponent> Whole;
	TWeakObjectPtr<ABRPlayerSystems> Systems;
	TSharedPtr<class FWidgetRenderer> Renderer, MenuRenderer;
	TSharedPtr<class SWidget> OverlayWidget;

	bool bEquipped = false, bRaised = false, bFullscreen = false, bRecording = false, bNight = false, bMicrophone = false, bFirstPerson = true, bWasHiddenShadow = false;
	bool bLeanKey[2] = { false, false };
	int32 TimesRaised = 0;
	float Zoom = 1.f, ZoomGoal = 1.f, ZoomShown = 0.f, RecordTime = 0.f, Press = 0.f, Lean = 0.f, SeenTime = 0.f, NightTime = 0.f, Blur = 0.f, Free = 0.f, Run = 0.f, Low01 = 0.f, NextPicture = 0.f, NextOverlay = 0.f;
	/** 0..1 progress of each movement */
	FVector4f Rect = FVector4f(0, 0, 1, 1);
	float Equip = 0.f, Open = 0.f, Eye = 0.f, Pull = 0.f, Fold = 1.f, Bob = 0.f, BobAmount = 0.f;
	FRotator LastView = FRotator::ZeroRotator;
	FVector2D Sway = FVector2D::ZeroVector;
};
