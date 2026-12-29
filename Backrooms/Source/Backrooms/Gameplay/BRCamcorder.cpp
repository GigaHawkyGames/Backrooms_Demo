#include "BRCamcorder.h"
#include "BRHud.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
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
	if (IsRunningCommandlet() || !FSlateApplication::IsInitialized()) return;
	const auto Target = [this](int32 X, int32 Y, FLinearColor C) { UTextureRenderTarget2D* T = NewObject<UTextureRenderTarget2D>(this); T->ClearColor = C; T->InitCustomFormat(X, Y, PF_B8G8R8A8, false); return T; };
	Picture = Target(480, 270, FLinearColor::Black);
	Overlay = Target(960, 540, FLinearColor(0, 0, 0, 0));
	if (PictureMaterial) { EyeLook = UMaterialInstanceDynamic::Create(PictureMaterial, this); ScreenLook = UMaterialInstanceDynamic::Create(PictureMaterial, this); }
	if (ScreenMaterial)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(ScreenMaterial, this);
		M->SetTextureParameterValue(TEXT("Screen"), Picture);
		M->SetTextureParameterValue(TEXT("Overlay"), Overlay);
		const int32 Slot = Screen->GetMaterialIndex(TEXT("LCD"));
		Screen->SetMaterial(FMath::Max(Slot, 0), M);
	}
	Capture = NewObject<USceneCaptureComponent2D>(Owner, NAME_None, RF_Transient);
	Capture->SetupAttachment(Body);
	Capture->SetRelativeLocation(Lens + FVector(1, 0, 0));
	Capture->TextureTarget = Picture;
	Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Capture->bCaptureEveryFrame = false; Capture->bCaptureOnMovement = false; Capture->bAlwaysPersistRenderingState = true;
	Capture->ShowFlags.SetMotionBlur(false); Capture->ShowFlags.SetBloom(false); Capture->ShowFlags.SetAntiAliasing(false);
	Capture->HideComponent(Body); Capture->HideComponent(Screen);
	if (ScreenLook) Capture->PostProcessSettings.AddBlendable(ScreenLook, 1.f);
	Capture->RegisterComponent();
	OverlayWidget = SNew(SBRViewfinder).Systems(In).bSmall(true);
	Renderer = MakeShared<FWidgetRenderer>(true, true);
}

bool UBRCamcorderComponent::IsSettled() const
{
	const float E = bEquipped ? 1.f : 0.f;
	return FMath::IsNearlyEqual(Equip, E) && (!bEquipped || FMath::IsNearlyEqual(Open, 1.f)) && FMath::IsNearlyEqual(Eye, bRaised ? 1.f : 0.f);
}

void UBRCamcorderComponent::PlayAt(USoundBase* Sound, float Volume) const { if (Sound) UGameplayStatics::PlaySound2D(this, Sound, Volume); }

void UBRCamcorderComponent::SetEquipped(bool b)
{
	if (b == bEquipped) return;
	bEquipped = b;
	if (!b) { bRecording = false; SetRaised(false); } else Open = 0.f;
	PlayAt(b ? TakeSound : AwaySound, 0.8f);
}

void UBRCamcorderComponent::SetRaised(bool b)
{
	if (b == bRaised || (b && !bEquipped)) return;
	bRaised = b;
	Zoom = 1.f;
	if (!b)
	{
		if (bFullscreen) Blink = 1.f;
		bFullscreen = false;
	}
	PlayAt(ButtonSound, 0.25f);
}

void UBRCamcorderComponent::ToggleRecord()
{
	if (!bEquipped) return;
	bRecording = !bRecording;
	if (bRecording) RecordTime = 0.f;
	Press = 1.f; NextOverlay = 0.f;
	PlayAt(RecordSound, 0.7f);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(bRecording ? TEXT("Camcorder.RecordStart") : TEXT("Camcorder.RecordStop"));
}

void UBRCamcorderComponent::ToggleNight()
{
	if (!bEquipped) return;
	bNight = !bNight;
	Press = 1.f; NextOverlay = NextPicture = 0.f;
	PlayAt(ButtonSound, 0.7f);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(bNight ? TEXT("Camcorder.NightOn") : TEXT("Camcorder.NightOff"));
}

void UBRCamcorderComponent::ZoomBy(float D)
{
	if (!bEquipped) return;
	const float Old = Zoom;
	Zoom = FMath::Clamp(Zoom * (D > 0 ? 1.18f : 1.f / 1.18f), 1.f, MaxZoom);
	if (ZoomShown < 1.2f && Old != Zoom) PlayAt(ZoomSound, 0.25f);
	ZoomShown = 2.f;
}

void UBRCamcorderComponent::Reset()
{
	bEquipped = bRaised = bFullscreen = bRecording = bNight = false;
	Zoom = 1.f; Equip = Open = Eye = Press = Blink = ZoomShown = 0.f;
}

void UBRCamcorderComponent::Picturise(UMaterialInstanceDynamic* M, float Noise) const
{
	if (!M) return;
	M->SetScalarParameterValue(TEXT("Night"), bNight ? 1.f : 0.f);
	M->SetScalarParameterValue(TEXT("Range"), NightRange);
	M->SetScalarParameterValue(TEXT("Noise"), Noise);
}

void UBRCamcorderComponent::ApplyPicture(FPostProcessSettings& S)
{
	Picturise(EyeLook, 1.f);
	if (EyeLook) S.AddBlendable(EyeLook, 1.f);
	S.bOverride_SceneFringeIntensity = S.bOverride_VignetteIntensity = S.bOverride_MotionBlurAmount = true;
	S.SceneFringeIntensity = 0.8f; S.VignetteIntensity = 0.55f; S.MotionBlurAmount = 0.15f;
}

void UBRCamcorderComponent::Update(UBRHandsComponent* Hands, const FTransform& View, APawn* Pawn, bool bHidden, float Dt)
{
	if (!Body) return;
	const auto Ease = [](float A, float B, float X) { return FMath::SmoothStep(A, B, X); };
	const bool bOut = bEquipped && !bHidden;
	// the screen is opened once, when the camera is taken. Hidden = only out of sight for a moment, as it was
	const float WasOpen = Open;
	if (bOut) { Equip = FMath::Min(1.f, Equip + Dt / 0.6f); if (Equip > 0.62f) Open = FMath::Min(1.f, Open + Dt / 1.05f); }
	else if (Eye < 0.3f) Equip = FMath::Max(0.f, Equip - Dt / 0.34f);
	if ((WasOpen < 0.4f) != (Open < 0.4f)) PlayAt(ScreenSound, 0.6f);
	Eye = FMath::Clamp(Eye + Dt / 0.46f * (bRaised && bOut && Open > 0.9f ? 1.f : -1.f), 0.f, 1.f);
	if (!bFullscreen && Eye >= 1.f) { bFullscreen = true; Blink = 1.f; }
	if (bFullscreen && !bOut) bFullscreen = false;
	Blink = FMath::Max(0.f, Blink - Dt / 0.22f);
	Press = FMath::Max(0.f, Press - Dt / 0.26f);
	ZoomShown = FMath::Max(0.f, ZoomShown - Dt);
	if (bRecording) RecordTime += Dt;

	const bool bSeen = Equip > 0.005f && !bFullscreen;
	Body->SetVisibility(bSeen); Screen->SetVisibility(bSeen);
	const FRotator Now = View.Rotator();
	const FRotator Turn = (Now - LastView).GetNormalized();
	LastView = Now;
	if (!bSeen) { Sway = FVector2D::ZeroVector; return; }

	// weight of the thing: it lags behind the view, breathes, and moves with the steps
	const float Inv = Dt > 1e-4f ? 1.f / Dt : 0.f;
	Sway = FMath::Vector2DInterpTo(Sway, FVector2D(FMath::Clamp(Turn.Yaw * Inv, -160.f, 160.f), FMath::Clamp(Turn.Pitch * Inv, -120.f, 120.f)), Dt, 6.f);
	const float Speed = Pawn ? Pawn->GetVelocity().Size2D() : 0.f, T = GetWorld()->GetTimeSeconds();
	BobAmount = FMath::FInterpTo(BobAmount, FMath::Min(Speed / 260.f, 1.4f), Dt, 5.f);
	Bob += Dt * FMath::Lerp(5.5f, 11.f, FMath::Clamp(Speed / 450.f, 0.f, 1.f));
	const float Calm = 1.f - 0.7f * Eye;
	FTransform P;
	// first time: in front of the chest while the screen is opened. Then low in the hand
	FTransform Carry; Carry.Blend(Held, Low, Ease(0.75f, 1.f, Open));
	P.Blend(Away, Carry, 1.f - FMath::Pow(1.f - Equip, 3.f));
	const float Up = Ease(0, 1, Eye);
	FTransform E; E.Blend(P, AtEye, Up);
	E.AddToTranslation(FVector(5.f, 1.f, -1.5f) * FMath::Sin(Up * PI)); // an arc in front of the face, not through it
	E.AddToTranslation(Calm * FVector(0, -Sway.X * 0.012f + FMath::Sin(Bob) * 0.45f * BobAmount + FMath::Sin(T * 0.9f) * 0.12f, -Sway.Y * 0.012f - FMath::Abs(FMath::Cos(Bob)) * 0.6f * BobAmount + FMath::Sin(T * 1.7f) * 0.14f));
	E.SetRotation(FRotator(-Sway.Y * 0.03f * Calm, -Sway.X * 0.035f * Calm, Sway.X * 0.02f * Calm + FMath::Sin(Bob) * 0.8f * BobAmount * Calm).Quaternion() * E.GetRotation());
	// wall right in front: the arms fold instead of going through it
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRCamcorder), false, Pawn);
	const FVector From = View.GetLocation(), Dir = View.GetRotation().GetForwardVector();
	const float Free = GetWorld()->SweepSingleByChannel(Hit, From, From + Dir * 52.f, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(7.f), Q) ? Hit.Distance : 52.f;
	Pull = FMath::FInterpTo(Pull, FMath::Clamp((52.f - Free) / 40.f, 0.f, 1.f), Dt, 10.f);
	E.AddToTranslation(FVector(-14.f, 2.f, -7.f) * Pull);

	// and nothing between the eye and the camera: furniture, door frames, the friend
	const FTransform ViewW(View.GetRotation(), View.GetLocation());
	const FVector To = ViewW.TransformPosition(E.GetLocation()), Way = To - From;
	const float Clear = GetWorld()->SweepSingleByChannel(Hit, From, To + Way.GetSafeNormal() * 5.f, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(6.f), Q) ? FMath::Clamp(Hit.Distance / FMath::Max(Way.Size(), 1.f), 0.45f, 1.f) : 1.f;
	Fold = Clear < Fold ? FMath::FInterpTo(Fold, Clear, Dt, 22.f) : FMath::FInterpTo(Fold, Clear, Dt, 7.f);
	E.SetTranslation(E.GetTranslation() * Fold);

	const FTransform World = E * ViewW;
	Body->SetWorldTransform(World);
	FTransform Sc; Sc.Blend(ScreenClosed, ScreenOpen, Ease(0.34f, 0.78f, Open));
	Screen->SetRelativeTransform(Sc);

	// --- hands
	UBRHandsComponent::FTarget R;
	R.Palm = RightGrip * World; R.Weight = Ease(0.f, 0.25f, Equip); R.Fingers = RightFingers;
	const float Push = FMath::Sin(Press * PI);
	R.Fingers.AddBend(0, 9.f * Push, true);
	R.Fingers.AddBend(1, 6.f * FMath::Clamp(ZoomShown - 1.f, 0.f, 1.f), true);
	Hands->Request(true, R);
	UBRHandsComponent::FTarget L;
	const float OnScreen = Equip > 0.6f ? Ease(0.f, 0.34f, Open) * (1.f - Ease(0.80f, 1.f, Open)) : 0.f, Support = Ease(0.15f, 0.8f, Eye);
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

	// --- live picture on the small screen
	NextPicture -= Dt; NextOverlay -= Dt;
	if (Open < 0.36f) return;
	if (Capture && NextPicture <= 0.f)
	{
		NextPicture = 1.f / FMath::Max(bRaised || bRecording ? ScreenRate : ScreenRate * 0.55f, 1.f);
		Picturise(ScreenLook, 0.8f);
		Capture->FOVAngle = FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(32.f)) / Zoom));
		if (Pawn) { Capture->HiddenActors.Reset(); Capture->HiddenActors.Add(Pawn); }
		Capture->CaptureSceneDeferred();
	}
	if (Renderer && NextOverlay <= 0.f)
	{
		NextOverlay = ZoomShown > 0.f ? 0.07f : 0.25f;
		Renderer->DrawWidget(Overlay, OverlayWidget.ToSharedRef(), FVector2D(960, 540), Dt);
	}
}
