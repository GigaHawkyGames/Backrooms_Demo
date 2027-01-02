#include "BRCameraFeel.h"
#include "BRCamcorder.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

bool UBRCameraFeel::ProcessViewRotation(AActor*, float, FRotator&, FRotator& Delta)
{
	// the same movement of the mouse turns less when the picture is magnified
	const UBRCamcorderComponent* C = Camcorder.Get();
	if (C && C->IsFullscreen() && C->GetZoom() > 1.f) Delta *= FMath::Pow(C->GetZoom(), -0.75f);
	return false;
}

bool UBRCameraFeel::ModifyCamera(float Dt, FMinimalViewInfo& V)
{
	UBRCamcorderComponent* C = Camcorder.Get();
	const APawn* Pawn = CameraOwner && CameraOwner->PCOwner ? CameraOwner->PCOwner->GetPawn() : nullptr;
	const FRotator Turn = (V.Rotation - Last).GetNormalized();
	Last = V.Rotation;
	if (!C || !Pawn || !C->IsFirstPerson()) { Weight = 0.f; Lag = LagSpeed = FVector2D::ZeroVector; if (C) C->UpdateLean(Dt, 0.f); return false; }
	C->BaseFOV = V.FOV;
	// the camcorder comes very close to the eye on its way: nothing of it may be cut
	if ((C->GetEye() > 0.f && !C->IsFullscreen()) || C->GetReviewRise() > 0.f) V.PerspectiveNearClipPlane = 3.5f;
	// looking at the recordings: the head goes down a little, and the eyes see only the small screen in the end
	if (const float Rise = C->GetReviewRise(); Rise > 0.f)
	{
		V.Rotation.Pitch -= C->ReviewNod * Rise * FMath::Clamp((FRotator::NormalizeAxis(V.Rotation.Pitch) + 50.f) / 50.f, 0.f, 1.f);
		V.FOV = FMath::Lerp(V.FOV, C->GetReviewFOV(), C->GetReviewClose());
		// a recording already has the colours of the finished picture: it does not go through the film look a second time
		if (const float Closer = C->GetReviewClose(); Closer > 0.f)
		{
			FPostProcessSettings P;
			P.bOverride_ToneCurveAmount = P.bOverride_ExpandGamut = P.bOverride_BlueCorrection = P.bOverride_VignetteIntensity = P.bOverride_BloomIntensity = P.bOverride_FilmGrainIntensity = P.bOverride_SceneFringeIntensity = true;
			P.ToneCurveAmount = P.ExpandGamut = P.BlueCorrection = P.VignetteIntensity = P.BloomIntensity = P.FilmGrainIntensity = P.SceneFringeIntensity = 0.f;
			P.bOverride_ColorSaturation = P.bOverride_ColorContrast = P.bOverride_ColorGamma = P.bOverride_ColorGain = P.bOverride_ColorOffset = P.bOverride_SceneColorTint = P.bOverride_WhiteTemp = P.bOverride_WhiteTint = P.bOverride_ColorGradingIntensity = true;
			P.ColorSaturation = P.ColorContrast = P.ColorGamma = P.ColorGain = FVector4(1, 1, 1, 1); P.ColorOffset = FVector4(0, 0, 0, 0);
			P.SceneColorTint = FLinearColor::White; P.WhiteTemp = 6500.f; P.WhiteTint = 0.f; P.ColorGradingIntensity = 0.f;
			P.bOverride_LocalExposureHighlightContrastScale = P.bOverride_LocalExposureShadowContrastScale = P.bOverride_LocalExposureDetailStrength = true;
			P.LocalExposureHighlightContrastScale = P.LocalExposureShadowContrastScale = P.LocalExposureDetailStrength = 1.f;
			// and the eyes do not get used to the dark menu, which would make its frame too bright
			P.bOverride_AutoExposureSpeedUp = P.bOverride_AutoExposureSpeedDown = true; P.AutoExposureSpeedUp = P.AutoExposureSpeedDown = 0.02f;
			CameraOwner->AddCachedPPBlend(P, Closer, VTBlendOrder_Override);
		}
	}
	Weight = C->IsFullscreen() ? 1.f : FMath::Max(0.f, Weight - Dt / 0.2f);

	// --- lean, as far as there is room for the head
	const FVector Side = FRotationMatrix(FRotator(0, V.Rotation.Yaw, 0)).GetUnitAxis(EAxis::Y);
	float Room = 1.f;
	const float Want = C->GetLeanWanted(), Now = C->GetLean();
	if (const float Way = FMath::Abs(Want) > 0.01f ? FMath::Sign(Want) : FMath::Sign(Now); Way != 0.f)
	{
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BRLean), false, Pawn);
		if (Pawn->GetWorld()->SweepSingleByChannel(Hit, V.Location, V.Location + Side * Way * C->LeanOffset, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(15.f), Q))
			Room = Hit.bStartPenetrating ? 0.f : FMath::Clamp((Hit.Distance - 1.f) / FMath::Max(C->LeanOffset, 1.f), 0.f, 1.f);
	}
	C->UpdateLean(Dt, Room);
	const float L = C->GetLean();
	V.Location += Side * L * C->LeanOffset - FVector(0, 0, FMath::Abs(L) * C->LeanDrop);
	V.Rotation.Roll += L * C->LeanAngle;

	if (Weight <= 0.f) return false;
	V.FOV = C->GetPictureFOV();
	// --- hands. A longer lens shows every movement bigger, but the arms are also held tighter
	const float Hold = Weight * C->Handheld * (1.f - C->Stabilizer) * FMath::Pow(C->GetZoom(), -0.45f);
	Dt = FMath::Min(Dt, 0.05f); Clock += Dt;
	const FVector2D Rate = Dt > 1e-4f ? FVector2D(FMath::Clamp(Turn.Yaw / Dt, -240.f, 240.f), FMath::Clamp(Turn.Pitch / Dt, -160.f, 160.f)) : FVector2D::ZeroVector;
	const FVector2D Goal = Rate * -0.017f;
	LagSpeed += ((Goal - Lag) * 150.f - LagSpeed * 17.f) * Dt; Lag += LagSpeed * Dt;
	const float Speed = Pawn->GetVelocity().Size2D();
	Pace = FMath::FInterpTo(Pace, FMath::Clamp(Speed / 240.f, 0.f, 1.9f), Dt, 5.f);
	Phase += Dt * PI * FMath::Lerp(1.7f, 2.9f, FMath::Clamp((Speed - 120.f) / 330.f, 0.f, 1.f)); // one step = PI
	const auto N = [this](float F, float Seed) { return FMath::PerlinNoise1D(Clock * F + Seed); };
	const float Breath = FMath::Sin(Clock * 1.55f);
	V.Rotation.Yaw += Weight * Lag.X * C->Inertia + Hold * (N(0.55f, 3.1f) * 1.15f + N(1.9f, 41.f) * 0.22f + FMath::Sin(Phase) * 0.42f * Pace);
	V.Rotation.Pitch += Weight * Lag.Y * C->Inertia + Hold * (N(0.5f, 17.7f) * 0.95f + N(2.1f, 71.f) * 0.22f + Breath * 0.20f - FMath::Abs(FMath::Sin(Phase)) * 0.55f * Pace);
	V.Rotation.Roll += Hold * (N(0.42f, 29.3f) * 1.1f + FMath::Sin(Phase) * 0.75f * Pace) + Weight * Lag.X * 0.16f * C->Inertia;
	V.Location += Hold * (Side * FMath::Sin(Phase) * 1.1f * Pace + FVector(0, 0, Breath * 0.35f + (0.5f - FMath::Abs(FMath::Sin(Phase))) * 2.f * Pace));
	return false;
}
