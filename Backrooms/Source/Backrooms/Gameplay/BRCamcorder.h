// The camcorder in the hands of the player: equip, open the screen, raise to the eye, zoom, record, night view, put away. All poses are data of this component.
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
	/** Post process of the picture: noise in the dark, night view (parameters Night, Range, Noise) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") TObjectPtr<UMaterialInterface> PictureMaterial;
	/** Reach of the infrared lamp in cm */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float NightRange = 850.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float MaxZoom = 6.f;
	/** Pictures per second of the small screen while it is held low */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camcorder") float ScreenRate = 15.f;

	// --- Poses, relative to the view
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Away = FTransform(FRotator(-30, -35, 25), FVector(22, 22, -46));
	/** Carried in the hand while it is not being used */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Low = FTransform(FRotator(-7, -9, 9), FVector(34, 14.5, -17.5));
	/** On the way from Low to the eye */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform Held = FTransform(FRotator(3, -4, 0), FVector(36, 9, -11));
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform AtEye = FTransform(FRotator(0, 0, 0), FVector(27, 5, -3));
	/** Hands relative to the camcorder / to its screen */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform RightGrip;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FBRFingers RightFingers;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform LeftOnScreen;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FBRFingers LeftScreenFingers;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FTransform LeftSupport;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Poses") FBRFingers LeftSupportFingers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> TakeSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> AwaySound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ScreenSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ButtonSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> RecordSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sound") TObjectPtr<USoundBase> ZoomSound;

	void SetEquipped(bool b);
	void SetRaised(bool b);
	void ToggleRecord();
	void ToggleNight();
	void ZoomBy(float Direction);
	void Reset();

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
	/** Short dark moment when the eye reaches or leaves the camera */
	float GetBlink() const { return FMath::Clamp(Blink, 0.f, 1.f); }
	/** Out of sight, or not owned */
	bool IsStowed() const { return Equip <= 0.02f; }
	/** Free of any movement */
	UFUNCTION(BlueprintPure, Category="Camcorder") bool IsSettled() const;
	UFUNCTION(BlueprintPure, Category="Camcorder") UTextureRenderTarget2D* GetPicture() const { return Picture; }

	/** Fills the settings of the full screen picture */
	void ApplyPicture(FPostProcessSettings& S);

	void Setup(ABRPlayerSystems* InSystems);
	/** bHidden: something else needs the hands (phone, inspection, chores) */
	void Update(UBRHandsComponent* Hands, const FTransform& View, APawn* Pawn, bool bHidden, float DeltaSeconds);

private:
	void PlayAt(USoundBase* Sound, float Volume = 1.f) const;
	void Picturise(UMaterialInstanceDynamic* M, float Noise) const;

	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Screen;
	UPROPERTY(Transient) TObjectPtr<USceneCaptureComponent2D> Capture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Picture;
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Overlay;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> EyeLook;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> ScreenLook;
	TWeakObjectPtr<ABRPlayerSystems> Systems;
	TSharedPtr<class FWidgetRenderer> Renderer;
	TSharedPtr<class SWidget> OverlayWidget;

	bool bEquipped = false, bRaised = false, bFullscreen = false, bRecording = false, bNight = false;
	float Zoom = 1.f, ZoomShown = 0.f, RecordTime = 0.f, Blink = 0.f, Press = 0.f, NextPicture = 0.f, NextOverlay = 0.f;
	/** 0..1 progress of each movement */
	float Equip = 0.f, Open = 0.f, Eye = 0.f, Pull = 0.f, Fold = 1.f, Bob = 0.f, BobAmount = 0.f;
	FRotator LastView = FRotator::ZeroRotator;
	FVector2D Sway = FVector2D::ZeroVector;
};
