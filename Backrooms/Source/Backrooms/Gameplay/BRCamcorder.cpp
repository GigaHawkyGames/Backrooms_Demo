#include "BRCamcorder.h"
#include "BRFootage.h"
#include "BRFootageMenu.h"
#include "BRHud.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "SceneView.h"
#include "SceneViewExtension.h"

class FBRFreshView : public FSceneViewExtensionBase
{
public:
	FBRFreshView(const FAutoRegister& R) : FSceneViewExtensionBase(R) {}
	int32 Images = 0;
	virtual void SetupViewFamily(FSceneViewFamily&) override {}
	virtual void SetupView(FSceneViewFamily& Family, FSceneView& V) override
	{
		if (V.bIsSceneCapture || Images <= 0) return;
		Family.EngineShowFlags.SetDisableOcclusionQueries(true);
		--Images;
	}
	virtual void BeginRenderViewFamily(FSceneViewFamily&) override {}
};
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Slate/WidgetRenderer.h"

UBRCamcorderComponent::UBRCamcorderComponent()
{
	ScreenOpen = FTransform(FRotator(0, 90, 0));
}

void UBRCamcorderComponent::Setup(ABRPlayerSystems* In)
{
	Systems = In;
	AActor* Owner = GetOwner();
	const auto Make = [&](UStaticMesh* Mesh, USceneComponent* Parent)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		M->SetMobility(EComponentMobility::Movable);
		M->SetStaticMesh(Mesh);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetVisibility(false);
		if (Parent) M->SetupAttachment(Parent);
		M->RegisterComponent();
		return M;
	};
	Body = Make(BodyMesh, nullptr);
	Screen = Make(ScreenMesh, Body);
	Light = NewObject<USpotLightComponent>(Owner, NAME_None, RF_Transient);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(0.f);
	Light->SetAttenuationRadius(LightReach);
	Light->SetInnerConeAngle(LightInner); Light->SetOuterConeAngle(LightOuter);
	Light->SetVisibility(false);
	Light->RegisterComponent();
	if (IsRunningCommandlet() || !FSlateApplication::IsInitialized()) return;
	const auto Target = [this](int32 X, int32 Y, FLinearColor C) { UTextureRenderTarget2D* T = NewObject<UTextureRenderTarget2D>(this); T->ClearColor = C; T->InitCustomFormat(X, Y, PF_B8G8R8A8, false); return T; };
	Picture = Target(800, 450, FLinearColor::Black);
	Overlay = Target(960, 540, FLinearColor(0, 0, 0, 0));
	MenuPicture = Target(1600, 900, FLinearColor::Black); Nothing = Target(8, 8, FLinearColor(0, 0, 0, 0));
	Nothing->UpdateResourceImmediate(true);
	if (PictureMaterial) { EyeLook = UMaterialInstanceDynamic::Create(PictureMaterial, this); ScreenLook = UMaterialInstanceDynamic::Create(PictureMaterial, this); }
	if (ThroughMaterial) Through = UMaterialInstanceDynamic::Create(ThroughMaterial, this);
	if (ScreenMaterial)
	{
		Lcd = UMaterialInstanceDynamic::Create(ScreenMaterial, this);
		Lcd->SetTextureParameterValue(TEXT("Screen"), Picture);
		Lcd->SetTextureParameterValue(TEXT("Overlay"), Overlay);
		const int32 Slot = Screen->GetMaterialIndex(TEXT("LCD"));
		LcdSlot = FMath::Max(Slot, 0);
		Screen->SetMaterial(LcdSlot, Lcd);
		if (PlaybackMaterial) { Playback = UMaterialInstanceDynamic::Create(PlaybackMaterial, this); Playback->SetTextureParameterValue(TEXT("Screen"), MenuPicture); }
	}
	Capture = NewObject<USceneCaptureComponent2D>(Owner, NAME_None, RF_Transient);
	Capture->SetupAttachment(Body);
	Capture->SetRelativeLocation(Lens + FVector(1, 0, 0));
	Capture->TextureTarget = Picture;
	Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Capture->bCaptureEveryFrame = false; Capture->bCaptureOnMovement = false; Capture->bAlwaysPersistRenderingState = true;
	Capture->ShowFlags.SetMotionBlur(false); Capture->ShowFlags.SetBloom(false); Capture->ShowFlags.SetAntiAliasing(false);
	if (ScreenLook) Capture->PostProcessSettings.AddBlendable(ScreenLook, 1.f);
	if (bScreenBounce)
	{
		FPostProcessSettings& S = Capture->PostProcessSettings;
		S.bOverride_DynamicGlobalIlluminationMethod = true; S.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
		S.bOverride_ReflectionMethod = true; S.ReflectionMethod = EReflectionMethod::None;
		S.bOverride_LumenFinalGatherQuality = true; S.LumenFinalGatherQuality = 0.25f;
		S.bOverride_LumenFinalGatherLightingUpdateSpeed = true; S.LumenFinalGatherLightingUpdateSpeed = 4.f;
		Capture->ShowFlags.SetLumenGlobalIllumination(true);
	}
	Fresh = FSceneViewExtensions::NewExtension<FBRFreshView>();
	Capture->RegisterComponent();
	OverlayWidget = SNew(SBRViewfinder).Systems(In).bSmall(true);
	Renderer = MakeShared<FWidgetRenderer>(true, true);
	MenuRenderer = MakeShared<FWidgetRenderer>(false, true); // the texture itself is already sRGB: photographs must keep their colours
}

bool UBRCamcorderComponent::IsSettled() const
{
	const float E = bEquipped ? 1.f : 0.f;
	return !bReview && ReviewTime <= 0.f && FMath::IsNearlyEqual(Equip, E) && (!bEquipped || FMath::IsNearlyEqual(Open, 1.f)) && FMath::IsNearlyEqual(Eye, bRaised ? 1.f : 0.f);
}

void UBRCamcorderComponent::PlayAt(USoundBase* Sound, float Volume) const { if (Sound) UGameplayStatics::PlaySound2D(this, Sound, Volume); }

void UBRCamcorderComponent::SetEquipped(bool b)
{
	if (b == bEquipped) return;
	bEquipped = b;
	if (!b) { bRecording = false; SetRaised(false); } else { Open = 0.f; Warm = 4; }
	PlayAt(b ? TakeSound : AwaySound, 0.8f);
}

void UBRCamcorderComponent::SetRaised(bool b)
{
	if (b == bRaised || (b && !bEquipped)) return;
	bRaised = b;
	ZoomGoal = 1.f;
	if (b) ++TimesRaised;
	else { bFullscreen = false; bLeanKey[0] = bLeanKey[1] = false; }
	NextPicture = NextOverlay = 0.f; // what the small screen shows must be this very moment
	PlayAt(ButtonSound, 0.25f);
}

float UBRCamcorderComponent::GetLeanWanted() const { return bFullscreen ? float(bLeanKey[1]) - float(bLeanKey[0]) : 0.f; }

void UBRCamcorderComponent::UpdateLean(float Dt, float Room)
{
	const float Want = GetLeanWanted(), To = Want * Room;
	Lean = FMath::FInterpTo(Lean, To, Dt, Want != 0.f ? LeanInSpeed : LeanOutSpeed);
	if (Lean * Want >= 0.f && FMath::Abs(Lean) > Room) Lean = FMath::Sign(Lean) * Room; // a wall that comes closer pushes back at once
	if (Want == 0.f && FMath::Abs(Lean) < 0.002f) Lean = 0.f;
}

FTransform UBRCamcorderComponent::GetBodyTransform() const { return Body ? Body->GetComponentTransform() : FTransform::Identity; }

void UBRCamcorderComponent::ToggleMicrophone()
{
	if (!bEquipped) return;
	bMicrophone = !bMicrophone;
	Press = 1.f; NextOverlay = 0.f;
	PlayAt(ButtonSound, 0.6f);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(bMicrophone ? TEXT("Camcorder.MicOn") : TEXT("Camcorder.MicOff"));
}

void UBRCamcorderComponent::ToggleRecord()
{
	if (!bEquipped) return;
	if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this); F && Systems.IsValid()) { F->PressRecord(Systems.Get()); Press = 1.f; }
	else SetRecording(!bRecording);
}

float UBRCamcorderComponent::GetReviewRise() const { return FMath::SmoothStep(0.f, 1.f, ReviewTime / FMath::Max(ReviewRise, 0.05f)); }
float UBRCamcorderComponent::GetReviewClose() const { return FMath::SmoothStep(0.f, 1.f, (ReviewTime - ReviewRise - ReviewStay) / FMath::Max(ReviewClose, 0.05f)); }

void UBRCamcorderComponent::SetReview(bool b, TSharedPtr<SBRFootageMenu> InMenu)
{
	if (b == bReview || (b && !bEquipped)) return;
	bReview = b;
	if (b)
	{
		Menu = InMenu;
		// as many pixels as the view has: the recordings are seen as they were made
		if (const UGameViewportClient* V = GetWorld()->GetGameViewport())
		{
			FVector2D Z; V->GetViewportSize(Z);
			const int32 W = FMath::Clamp(FMath::RoundToInt(FMath::Min(Z.X, Z.Y * 16.0 / 9.0)), 1280, 2560) / 16 * 16;
			if (MenuPicture->SizeX != W) MenuPicture->ResizeTarget(W, W * 9 / 16);
		}
		bBackToEye = bRaised;
		if (bRaised) SetRaised(false);
		PlayAt(ButtonSound, 0.6f);
	}
	else
	{
		ReviewTime = FMath::Min(ReviewTime, ReviewRise + ReviewClose); // it does not wait in front of the chest on the way back
		if (bBackToEye) { SetRaised(true); --TimesRaised; }
	}
}

void UBRCamcorderComponent::SetRecording(bool b)
{
	if (b == bRecording || (b && !bEquipped)) return;
	bRecording = b;
	if (bRecording) RecordTime = 0.f;
	Press = 1.f; NextOverlay = 0.f;
	PlayAt(RecordSound, 0.7f);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(bRecording ? TEXT("Camcorder.RecordStart") : TEXT("Camcorder.RecordStop"));
}

void UBRCamcorderComponent::ToggleNight()
{
	if (!bEquipped) return;
	bNight = !bNight;
	Press = 1.f; NextOverlay = NextPicture = 0.f; Blur = 1.f;
	PlayAt(ButtonSound, 0.7f);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(bNight ? TEXT("Camcorder.NightOn") : TEXT("Camcorder.NightOff"));
}

void UBRCamcorderComponent::ZoomBy(float D)
{
	if (!bEquipped) return;
	const float Old = ZoomGoal;
	ZoomGoal = FMath::Clamp(ZoomGoal * (D > 0 ? 1.18f : 1.f / 1.18f), 1.f, MaxZoom);
	if (ZoomShown < 1.2f && Old != ZoomGoal) PlayAt(ZoomSound, 0.25f);
	ZoomShown = 2.f;
}

void UBRCamcorderComponent::Reset()
{
	bReview = bBackToEye = false; ReviewTime = 0.f;
	bEquipped = bRaised = bFullscreen = bRecording = bNight = bMicrophone = bLeanKey[0] = bLeanKey[1] = false;
	Zoom = ZoomGoal = 1.f; Equip = Open = Eye = Press = ZoomShown = Lean = NightTime = 0.f; TimesRaised = 0;
}

void UBRCamcorderComponent::Picturise(UMaterialInstanceDynamic* M, float Noise) const
{
	if (!M) return;
	// the infrared filter turns first (the picture goes dark), then the lamp warms up, a little too bright until the iris closes
	const float T = NightTime;
	M->SetScalarParameterValue(TEXT("Night"), FMath::SmoothStep(0.f, 0.3f, T));
	M->SetScalarParameterValue(TEXT("Lamp"), FMath::SmoothStep(0.22f, 0.72f, T) * (1.f + 0.55f * FMath::Sin(FMath::Clamp((T - 0.5f) / 0.5f, 0.f, 1.f) * PI)));
	M->SetScalarParameterValue(TEXT("Range"), NightRange);
	M->SetScalarParameterValue(TEXT("Noise"), Noise * Grain);
	M->SetScalarParameterValue(TEXT("Vignette"), Vignette);
	M->SetScalarParameterValue(TEXT("Soft"), Blur);
	M->SetScalarParameterValue(TEXT("Exposure"), Exposure * (1.f + 0.16f * FMath::Exp(-SeenTime * 5.f)));
}

bool UBRCamcorderComponent::ApplyPicture(FPostProcessSettings& S)
{
	if (bFullscreen)
	{
		Picturise(EyeLook, 1.f);
		if (EyeLook) S.AddBlendable(EyeLook, 1.f);
		S.bOverride_MotionBlurAmount = true; S.MotionBlurAmount = 0.1f;
		return true;
	}
	// last part of the way: the small screen grows until it is all there is to see
	const float T = FMath::SmoothStep(0.78f, 1.f, Eye);
	if (!Through || !bFirstPerson || Equip <= 0.f || T <= 0.f) return false;
	Through->SetVectorParameterValue(TEXT("Rect"), FLinearColor(Rect.X, Rect.Y, Rect.Z, Rect.W));
	Through->SetScalarParameterValue(TEXT("Amount"), T);
	S.AddBlendable(Through, 1.f);
	return true;
}

void UBRCamcorderComponent::UpdateOwnBody(UBRHandsComponent* Hands, APawn* Pawn, bool bShow, bool bLeftArm)
{
	const ACharacter* C = Cast<ACharacter>(Pawn);
	USkeletalMeshComponent* Mesh = C ? C->GetMesh() : nullptr;
	if (bShow && Mesh && !Mesh->bOwnerNoSee)
	{
		if (!OwnBody || OwnBody->GetOwner() != Pawn)
		{
			OwnBody = NewObject<USkeletalMeshComponent>(Pawn, NAME_None, RF_Transient);
			OwnBody->SetupAttachment(Mesh);
			OwnBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			OwnBody->SetOnlyOwnerSee(true); OwnBody->SetCastShadow(false); OwnBody->SetVisibleInRayTracing(false); // mirrors show the whole body, not this copy
			OwnBody->bUseAttachParentBound = true;
			OwnBody->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			OwnBody->SetForcedLOD(1);
			OwnBody->RegisterComponent();
			OwnBody->SetComponentTickEnabled(false);
		}
		if (OwnBody->GetSkeletalMeshAsset() != Mesh->GetSkeletalMeshAsset()) OwnBody->SetSkeletalMeshAsset(Mesh->GetSkeletalMeshAsset());
		for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i) if (OwnBody->GetMaterial(i) != Mesh->GetMaterial(i)) OwnBody->SetMaterial(i, Mesh->GetMaterial(i));
		Whole = Mesh; bWasHiddenShadow = Mesh->bCastHiddenShadow;
		Mesh->SetCastHiddenShadow(true); Mesh->SetOwnerNoSee(true);
		OwnBody->SetVisibility(true);
	}
	else if (!bShow && Whole.IsValid())
	{
		Whole->SetOwnerNoSee(false); Whole->SetCastHiddenShadow(bWasHiddenShadow);
		Whole.Reset();
		if (OwnBody) OwnBody->SetVisibility(false);
	}
	Hands->Mirror(Whole.IsValid() ? OwnBody.Get() : nullptr, bLeftArm);
}

void UBRCamcorderComponent::LeaveOut(APawn* Pawn, bool bOut)
{
	// The lists of hidden actors of a capture are not used: the shadow maps of the lamps belong to all the views, and whatever was
	// in those lists lost its shadow in the eyes of the player too, each time the small screen was drawn.
	if (bOut == !LeftOut.IsEmpty()) return;
	for (const TWeakObjectPtr<UPrimitiveComponent>& P : LeftOut) if (P.IsValid()) P->SetHiddenInSceneCapture(false);
	for (const TWeakObjectPtr<UPrimitiveComponent>& P : Shaded) if (P.IsValid()) P->SetCastHiddenShadow(false);
	LeftOut.Reset(); Shaded.Reset();
	if (!bOut) return;
	const auto Add = [this](UPrimitiveComponent* P) { if (P && !P->bHiddenInSceneCapture) { P->SetHiddenInSceneCapture(true); LeftOut.Add(P); } };
	Add(Body); Add(Screen);
	if (!Pawn) return;
	TInlineComponentArray<UMeshComponent*> All(Pawn);
	for (UMeshComponent* M : All) if (M->IsVisible())
	{
		Add(M);
		if (M->CastShadow && !M->bCastHiddenShadow) { M->SetCastHiddenShadow(true); Shaded.Add(M); }
	}
}

void UBRCamcorderComponent::UpdateLight(const FTransform& View, const FTransform& World, APawn* Pawn, float Dt)
{
	if (!Light) return;
	const float Want = bEquipped && LightLumens > 0.f ? Equip * (1.f - FMath::SmoothStep(0.f, 0.3f, NightTime) * FMath::SmoothStep(0.5f, 1.f, Eye)) : 0.f;
	LightNow = Equip <= 0.005f ? 0.f : FMath::FInterpTo(LightNow, Want, Dt, 14.f);
	const bool bOn = LightNow > 0.01f;
	if (Light->IsVisible() != bOn) { Light->SetVisibility(bOn); LightAim = View.GetRotation(); }
	if (!bOn) return;
	Light->SetIntensity(LightLumens * LightNow);
	// in front of the lens, so that neither the camera nor the hand are ever in its way. It points where the player looks, with a little of the wrist
	const FQuat Aim = FQuat::Slerp(View.GetRotation(), World.GetRotation(), 0.25f) * FRotator(-4.f, 0.f, 0.f).Quaternion();
	LightAim = FMath::QInterpTo(LightAim, Aim, Dt, 16.f);
	Light->SetWorldLocationAndRotation(World.TransformPosition(Lens + FVector(3.f, 0.f, 1.5f)), LightAim);
}

void UBRCamcorderComponent::Update(UBRHandsComponent* Hands, const FTransform& View, APawn* Pawn, bool bInFirstPerson, bool bHidden, float Dt)
{
	if (!Body) return;
	const auto Ease = [](float A, float B, float X) { return FMath::SmoothStep(A, B, X); };
	bFirstPerson = bInFirstPerson;
	const bool bOut = bEquipped && !bHidden;
	// the screen is opened once, when the camera is taken. Hidden = only out of sight for a moment, as it was
	const float WasOpen = Open;
	if (bOut) { Equip = FMath::Min(1.f, Equip + Dt / 0.6f); if (Equip > 0.62f) Open = FMath::Min(1.f, Open + Dt / 1.05f); }
	else if (Eye < 0.3f) Equip = FMath::Max(0.f, Equip - Dt / 0.34f);
	if ((WasOpen < 0.4f) != (Open < 0.4f)) PlayAt(ScreenSound, 0.6f);
	// recordings: starts when it has almost left the eye, and the eye waits until it is over
	const float Longest = ReviewRise + ReviewStay + ReviewClose;
	if (bReview && bOut && Eye < 0.12f && Open > 0.9f) ReviewTime = FMath::Min(Longest, ReviewTime + Dt);
	else if (!bReview || !bOut)
	{
		if (ReviewTime > ReviewRise && ReviewTime < ReviewRise + ReviewStay) ReviewTime = ReviewRise;
		ReviewTime = FMath::Max(0.f, ReviewTime - Dt * 1.35f);
	}
	const bool bUp = bRaised && bOut && Open > 0.9f && ReviewTime < 0.2f;
	Eye = FMath::Clamp(Eye + (bUp ? Dt / FMath::Max(RaiseSeconds, 0.05f) : -Dt / FMath::Max(LowerSeconds, 0.05f)), 0.f, 1.f);
	const bool bWas = bFullscreen;
	bFullscreen = bUp && Eye >= 1.f && bFirstPerson;
	if (Fresh && Eye > 0.3f && Eye < 1.f) Fresh->Images = 6;
	if (bWas && !bFullscreen) NextPicture = NextOverlay = 0.f;
	SeenTime = bFullscreen ? SeenTime + Dt : 0.f;
	Press = FMath::Max(0.f, Press - Dt / 0.26f);
	ZoomShown = FMath::Max(0.f, ZoomShown - Dt);
	Zoom = FMath::Exp(FMath::FInterpTo(FMath::Loge(Zoom), FMath::Loge(ZoomGoal), Dt, bRaised ? 7.f : 14.f));
	NightTime = FMath::FInterpConstantTo(NightTime, bNight ? 1.f : 0.f, Dt, bNight ? 1.7f : 3.4f);
	Blur = FMath::Max(FMath::FInterpTo(Blur, 0.f, Dt, 4.f), FMath::Min(1.f, 1.6f * FMath::Abs(FMath::Loge(ZoomGoal / Zoom))));
	if (bRecording) RecordTime += Dt;

	const bool bSeen = Equip > 0.005f;
	if (const ACharacter* Who = Cast<ACharacter>(Pawn); Who && Who != Lamped.Get())
	{
		Lamped = Who;
		if (bNoHeadLamp) { TInlineComponentArray<USpotLightComponent*> Found(Who); for (USpotLightComponent* L : Found) L->SetVisibility(false); }
	}
	// the hand reaches far out of the box of the body: looking up, the whole mesh was left out of the image and the hand with it
	if (const ACharacter* Who = Cast<ACharacter>(Pawn)) { const float Wide = bSeen && bFirstPerson ? 2.f : 1.f; if (Who->GetMesh()->BoundsScale != Wide) Who->GetMesh()->SetBoundsScale(Wide); }
	// while its own picture fills the view it is still there, in front of the face: only its shadow is drawn
	LeaveOut(Pawn, bSeen && bFirstPerson && Eye > 0.f && Eye < 1.f);
	const bool bShade = bFullscreen || !LeftOut.IsEmpty();
	if (Body->bCastHiddenShadow != bShade) { Body->SetCastHiddenShadow(bShade); Screen->SetCastHiddenShadow(bShade); }
	Body->SetVisibility(bSeen && !bFullscreen); Screen->SetVisibility(bSeen && !bFullscreen);
	const FRotator Now = View.Rotator();
	const FRotator Turn = (Now - LastView).GetNormalized();
	LastView = Now;
	if (!bSeen) { UpdateLight(View, View, Pawn, Dt); Sway = FVector2D::ZeroVector; UpdateOwnBody(Hands, Pawn, false, false); return; }

	// weight of the thing: it lags behind the view, breathes, and moves with the steps
	const float Inv = Dt > 1e-4f ? 1.f / Dt : 0.f;
	Sway = FMath::Vector2DInterpTo(Sway, FVector2D(FMath::Clamp(Turn.Yaw * Inv, -160.f, 160.f), FMath::Clamp(Turn.Pitch * Inv, -120.f, 120.f)), Dt, 6.f);
	const ACharacter* Man = Cast<ACharacter>(Pawn);
	const float Speed = Pawn ? Pawn->GetVelocity().Size2D() : 0.f, T = GetWorld()->GetTimeSeconds();
	BobAmount = FMath::FInterpTo(BobAmount, FMath::Min(Speed / 260.f, 1.6f), Dt, 5.f);
	Run = FMath::FInterpTo(Run, FMath::Clamp((Speed - 270.f) / 110.f, 0.f, 1.f), Dt, 5.f);
	Low01 = FMath::FInterpTo(Low01, Man && Man->bIsCrouched ? 1.f : 0.f, Dt, 6.f);
	Bob += Dt * FMath::Lerp(5.5f, 11.f, FMath::Clamp(Speed / 450.f, 0.f, 1.f));
	const float X01 = FMath::Clamp(Eye / 0.86f, 0.f, 1.f), Way = FMath::Lerp(X01 * X01 * (3.f - 2.f * X01), 1.f - FMath::Square(1.f - X01), 0.4f), Calm = 1.f - 0.75f * Way;
	const FTransform ViewW(View.GetRotation(), View.GetLocation());
	// first time: in front of the chest while the screen is opened. Then low in the hand, which follows the look up and down only in part
	FTransform Carry; Carry.Blend(Held, Low, Ease(0.75f, 1.f, Open));
	FTransform P;
	P.Blend(Away, Carry, 1.f - FMath::Pow(1.f - Equip, 3.f));
	const auto Extra = [&P](const FTransform& X, float W) { P.AddToTranslation(X.GetTranslation() * W); P.SetRotation((X.Rotator() * W).Quaternion() * P.GetRotation()); };
	Extra(RunExtra, Run); Extra(CrouchExtra, Low01);
	P.AddToTranslation(FVector(FMath::Sin(Bob) * 1.6f * Run, -Sway.X * 0.012f + FMath::Sin(Bob) * (0.45f + 0.9f * Run) * BobAmount + FMath::Sin(T * 0.9f) * 0.12f, -Sway.Y * 0.012f - FMath::Abs(FMath::Cos(Bob)) * (0.6f + 0.7f * Run) * BobAmount + FMath::Sin(T * 1.7f) * 0.14f));
	P.SetRotation(FRotator(-Sway.Y * 0.03f + FMath::Cos(Bob) * 3.f * Run, -Sway.X * 0.035f, Sway.X * 0.02f + FMath::Sin(Bob) * (0.8f + 1.6f * Run) * BobAmount).Quaternion() * P.GetRotation());
	const FTransform CarryW(FRotator(Now.Pitch * (Now.Pitch < 0.f ? 0.5f : FollowUp), Now.Yaw, 0.f), View.GetLocation());
	FTransform LowInView = (P * CarryW).GetRelativeTransform(ViewW);
	const float Rise = GetReviewRise(), Closer = GetReviewClose();
	if (Rise > 0.f)
	{
		FTransform Chest = Review;
		Chest.AddToTranslation(FVector(0.f, FMath::Sin(T * 0.8f) * 0.12f, FMath::Sin(T * 1.6f) * 0.14f));
		// never completely straight: it is held by a hand
		const FQuat Hand = FRotator(FMath::Sin(T * 0.7f) * 0.25f, 1.2f + FMath::Sin(T * 0.55f) * 0.3f, -0.7f + FMath::Sin(T * 0.9f) * 0.2f).Quaternion();
		const FTransform Front(Hand, FVector(EyeDistance, 0.f, FMath::Sin(T * 1.6f) * 0.015f) - Hand.RotateVector(ScreenCentre));
		FTransform V; V.Blend(LowInView, Chest, Rise);
		V.AddToTranslation(FVector(0.f, 2.f, -3.5f) * FMath::Sin(Rise * PI)); // comes up from below
		LowInView.Blend(V, Front, Closer);
	}
	// at the eye: the middle of the small screen exactly in front, and then it only comes closer
	const float Near = bFirstPerson && !bFullscreen ? EyeDistance : FaceDistance;
	const FTransform AtEye(FQuat::Identity, FVector(Near, 0, 0) - ScreenCentre);
	FTransform E; E.Blend(LowInView, AtEye, Way);
	E.AddToTranslation(FVector(7.f, 1.5f, -2.5f) * FMath::Sin(Way * PI)); // an arc in front of the face, not through it
	E.SetRotation(FQuat::Slerp(FQuat::Identity, FRotator(5.f, 3.f, -7.f).Quaternion(), FMath::Sin(Way * PI) * (bRaised ? 1.f : 0.6f)) * E.GetRotation()); // the wrist turns on the way
	if (Way >= 1.f) E.SetRotation(FQuat::Identity);
	// wall right in front: the arms fold instead of going through it
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRCamcorder), false, Pawn);
	const FVector From = View.GetLocation(), Dir = View.GetRotation().GetForwardVector();
	const float Ahead = GetWorld()->SweepSingleByChannel(Hit, From, From + Dir * 52.f, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(7.f), Q) ? Hit.Distance : 52.f;
	Pull = FMath::FInterpTo(Pull, FMath::Clamp((52.f - Ahead) / 40.f, 0.f, 1.f), Dt, 10.f);
	E.AddToTranslation(FVector(-14.f, 2.f, -7.f) * Pull * (1.f - Way) * (1.f - Rise));

	// and nothing between the eye and the camera: furniture, door frames, the friend
	const FVector To = ViewW.TransformPosition(E.GetLocation()), Reach = To - From;
	const float Clear = GetWorld()->SweepSingleByChannel(Hit, From, To + Reach.GetSafeNormal() * 5.f, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(6.f), Q) ? FMath::Clamp(Hit.Distance / FMath::Max(Reach.Size(), 1.f), 0.45f, 1.f) : 1.f;
	Fold = Clear < Fold ? FMath::FInterpTo(Fold, Clear, Dt, 22.f) : FMath::FInterpTo(Fold, Clear, Dt, 7.f);
	E.SetTranslation(E.GetTranslation() * FMath::Lerp(Fold, 1.f, FMath::Max(Way, Rise)));

	FTransform World = E * ViewW;
	// seen from outside (and for the shadow) it goes to the face the body really has: bent to the side, crouched
	if ((!bFirstPerson || bFullscreen) && Way > 0.f && Hands->HasHead())
		if (const ACharacter* Who = Cast<ACharacter>(Pawn))
			World.AddToTranslation((Who->GetMesh()->GetComponentTransform().TransformPosition(Hands->GetHead()) + FVector(0, 0, EyesAboveHead) + FRotator(0, Now.Yaw, 0).Vector() * EyesAheadHead - View.GetLocation()) * Way);
	Body->SetWorldTransform(World);
	UpdateLight(View, World, Pawn, Dt);
	FTransform Sc; Sc.Blend(ScreenClosed, ScreenOpen, Ease(0.34f, 0.78f, Open));
	Screen->SetRelativeTransform(Sc);
	// place of the small screen in the view, 0..1
	if (const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr)
	{
		FSceneViewProjectionData D;
		const ULocalPlayer* LP = PC->GetLocalPlayer();
		const float Asked = PC->PlayerCameraManager ? FMath::Tan(FMath::DegreesToRadians(PC->PlayerCameraManager->GetFOVAngle() * 0.5f)) : 0.f;
		if (LP && LP->ViewportClient && Asked > 0.f && LP->GetProjectionData(LP->ViewportClient->Viewport, D) && D.ProjectionMatrix.M[0][0] > 0.0) Widen = 1.f / (float(D.ProjectionMatrix.M[0][0]) * Asked);
	}
	if (const FVector C = E.TransformPosition(ScreenCentre); C.X > 1.f && GEngine && GEngine->GameViewport)
	{
		FVector2D Size; GEngine->GameViewport->GetViewportSize(Size);
		const float Tan = FMath::Tan(FMath::DegreesToRadians(BaseFOV * 0.5f)) * Widen, Tall = Tan * Size.Y / FMath::Max(Size.X, 1.f);
		const FVector2D W(ScreenSize.X / (2.f * C.X * Tan), ScreenSize.Y / (2.f * C.X * Tall)), Mid(0.5f + C.Y / (2.f * C.X * Tan), 0.5f - C.Z / (2.f * C.X * Tall));
		Rect = FVector4f(Mid.X - W.X * 0.5f, Mid.Y - W.Y * 0.5f, W.X, W.Y);
	}

	// --- hands
	UBRHandsComponent::FTarget R;
	R.Palm = RightGrip * World; R.Weight = Ease(0.f, 0.25f, Equip); R.Fingers = RightFingers;
	const float Push = FMath::Sin(Press * PI);
	R.Fingers.AddBend(0, 9.f * Push, true);
	R.Fingers.AddBend(1, 6.f * FMath::Clamp(ZoomShown - 1.f, 0.f, 1.f), true);
	Hands->Request(true, R);
	UBRHandsComponent::FTarget L;
	// the left hand goes with the body. With both hands it holds the camera at the eye, except when running
	Free = FMath::FInterpConstantTo(Free, Run > 0.35f ? 1.f : 0.f, Dt, 3.f);
	const float OnScreen = Equip > 0.6f ? Ease(0.f, 0.34f, Open) * (1.f - Ease(0.80f, 1.f, Open)) : 0.f, Support = bTwoHands ? Ease(0.15f, 0.8f, Eye) * (1.f - Ease(0.f, 1.f, Free)) : 0.f;
	if (OnScreen > 0.001f && Support < 0.001f)
	{
		const FTransform Goal = LeftOnScreen * (Sc * World), Rest = Hands->GetRestPalm(false);
		L.Palm.Blend(Rest, Goal, OnScreen); L.Weight = FMath::Min(1.f, OnScreen * 1.6f); L.Fingers = LeftScreenFingers;
		// comes from below and in front, never through the camera
		L.Palm.AddToTranslation(-View.GetRotation().GetRightVector() * 9.f * FMath::Sin(OnScreen * PI));
	}
	else if (Support > 0.001f)
	{
		L.Palm.Blend(Hands->GetRestPalm(false), LeftSupport * World, Support); L.Weight = Support; L.Fingers = LeftSupportFingers;
	}
	Hands->Request(false, L);
	Hands->SetLean(Lean * LeanBody);
	UpdateOwnBody(Hands, Pawn, bFullscreen, Support < 0.3f);
	if (bFullscreen) return;

	// --- live picture on the small screen
	NextPicture -= Dt; NextOverlay -= Dt;
	if (const bool bMenu = ReviewTime > 0.f && Menu.IsValid(); bMenu != bLcdMenu)
	{
		bLcdMenu = bMenu; NextPicture = NextOverlay = 0.f;
		if (Playback) Screen->SetMaterial(LcdSlot, bMenu ? Playback : Lcd);
		else if (Lcd) { Lcd->SetTextureParameterValue(TEXT("Screen"), bMenu ? MenuPicture : Picture); Lcd->SetTextureParameterValue(TEXT("Overlay"), bMenu ? Nothing : Overlay); }
	}
	if (bLcdMenu)
	{
		Menu->Boot = FMath::Min(1.f, Menu->Boot + Dt / 0.8f);
		if (MenuRenderer && NextOverlay <= 0.f) { NextOverlay = 1.f / 65.f; MenuRenderer->DrawWidget(MenuPicture, Menu.ToSharedRef(), FVector2D(MenuPicture->SizeX, MenuPicture->SizeY), Dt); }
		return;
	}
	if (Open < 0.36f && Warm <= 0) return;
	const bool bMoving = Eye > 0.f && Eye < 1.f && bFirstPerson;
	if (Capture && NextPicture <= 0.f)
	{
		NextPicture = bMoving ? 0.f : 1.f / FMath::Max(bRaised || bRecording ? ScreenRate : ScreenRate * 0.55f, 1.f);
		Picturise(ScreenLook, 0.8f);
		Capture->FOVAngle = GetDrawnFOV();
		// near the eye it shows already what is going to fill the view
		FTransform Look; Look.Blend(FTransform(World.GetRotation(), World.TransformPosition(Lens + FVector(1, 0, 0))), ViewW, Ease(0.35f, 0.9f, Eye));
		Capture->SetWorldTransform(Look);
		if (Warm > 0)
		{
			if (Through) { Through->SetScalarParameterValue(TEXT("Amount"), 0.f); Capture->PostProcessSettings.AddBlendable(Through, --Warm > 0 ? 1.f : 0.f); }
			else --Warm;
			NextPicture = 0.f;
		}
		Capture->CaptureSceneDeferred();
	}
	if (Renderer && NextOverlay <= 0.f)
	{
		NextOverlay = bMoving ? 0.f : 0.25f;
		Renderer->DrawWidget(Overlay, OverlayWidget.ToSharedRef(), FVector2D(960, 540), Dt);
	}
}
