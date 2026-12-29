#include "BRWater.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UBRPourComponent::UBRPourComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	SetCanEverAffectNavigation(false);
	SetMobility(EComponentMobility::Movable);
	bReceivesDecals = false;
}

void UBRPourComponent::Begin(const FBRPour& In, const FTransform& InObject, USoundAttenuation* Attenuation)
{
	Pour = In; Object = FTransform(InObject.GetRotation(), InObject.GetLocation()); Fade = Attenuation;
	SetStaticMesh(Pour.Drop);
	SetWorldLocation(Object.GetLocation());
	Drops.Init(FDrop(), 280);
	Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Drops.Num());
	ClearInstances();
	AddInstances(Places, false);
	Flow = Due = 0.f; Alive = Splashes = Missed = Next = 0; bHasLast = false;
}

void UBRPourComponent::Advance(const FTransform& Can, bool bAlive, float Dt)
{
	if (Dt <= 0.f || Drops.Num() == 0) return;
	// a slow frame is cut into short steps along the way of the can: in one long step the drops would jump over the pot
	const int32 Steps = FMath::Clamp(FMath::CeilToInt(Dt * 90.f), 1, 60);
	const FTransform From = bHasLast && bAlive ? Last : Can;
	for (int32 i = 1; i <= Steps; ++i)
	{
		FTransform At = Can;
		if (i < Steps) At.Blend(From, Can, float(i) / Steps);
		Step(At, bAlive, Dt / Steps);
	}

	if (Pour.Sound)
	{
		if (Flow > 0.05f && !Voice) { Voice = UGameplayStatics::SpawnSoundAttached(Pour.Sound, this, NAME_None, Can.TransformPositionNoScale(Pour.Rose), EAttachLocation::KeepWorldPosition, false, 1.f, 1.f, 0.f, Fade); if (Voice) Voice->FadeIn(0.2f, 1.f); }
		if (Voice) { Voice->SetVolumeMultiplier(FMath::Max(Pour.Volume * Flow, 0.01f)); if (Flow <= 0.05f) { Voice->FadeOut(0.25f, 0.f); Voice = nullptr; } }
	}
	SetVisibility(Alive > 0);
	BatchUpdateInstancesTransforms(0, Places, false, true, true);
}

void UBRPourComponent::Step(const FTransform& Can, bool bAlive, float Dt)
{
	const FVector Rose = Can.TransformPositionNoScale(Pour.Rose), Facing = Can.TransformVectorNoScale(Pour.Facing.GetSafeNormal());
	const FVector Before = bHasLast ? Last.TransformPositionNoScale(Pour.Rose) : Rose;
	const FVector Moving = ((Rose - Before) / Dt).GetClampedToMaxSize(120.f);
	const float Head = Can.TransformPositionNoScale(Pour.Level).Z - Rose.Z; // height of water above the holes
	const float Want = bAlive ? FMath::SmoothStep(0.f, 6.f, Head) : 0.f;
	Flow = FMath::FInterpTo(Flow, Want, Dt, Want > Flow ? 7.f : 11.f);
	if (Want <= 0.f && Flow < 0.03f) Flow = 0.f;
	Last = Can; bHasLast = true;

	const auto Add = [this](const FVector& P, const FVector& V, float Size, float Life, bool bSplash)
	{
		FDrop& D = Drops[Next]; Next = (Next + 1) % Drops.Num();
		D.P = P; D.V = V; D.Size = Size; D.Life = Life; D.bSplash = bSplash;
	};
	// the holes of the rose: rings. A weak flow only comes out of the lower ones
	FVector Side = FVector::CrossProduct(Facing, FVector::UpVector).GetSafeNormal(); if (Side.IsNearlyZero()) Side = FVector::RightVector;
	const FVector Up = FVector::CrossProduct(Side, Facing).GetSafeNormal();
	if (bAlive) Due += Dt * 460.f * Flow;
	while (Due >= 1.f)
	{
		Due -= 1.f;
		const int32 Ring = FMath::RandRange(0, 2), Holes = 5 + Ring * 5;
		const float A = 2 * PI * FMath::RandRange(0, Holes - 1) / Holes, R = Pour.RoseRadius * (0.25f + 0.33f * Ring);
		const float Height = FMath::Sin(A) * R;
		if (Height > FMath::Lerp(-0.6f, 1.05f, Flow) * Pour.RoseRadius) continue;
		const FVector Out = Side * FMath::Cos(A) * R + Up * Height;
		const FVector V = (Facing + Out * (0.045f / FMath::Max(Pour.RoseRadius * 0.4f, 0.1f))) * (FMath::Lerp(42.f, 62.f, Flow) * FMath::FRandRange(0.93f, 1.07f)) + Moving + FMath::VRand() * 1.5f;
		const float Lead = FMath::FRand() * Dt; // spread inside the frame
		Add(Rose + Out + V * Lead, V, FMath::FRandRange(0.16f, 0.25f), 1.2f, false);
	}

	Alive = 0;
	const float G = -981.f;
	const FVector Base = GetComponentLocation();
	for (int32 i = 0; i < Drops.Num(); ++i)
	{
		FDrop& D = Drops[i];
		if (D.Life <= 0.f) { Places[i].SetScale3D(FVector::ZeroVector); continue; }
		D.Life -= Dt;
		D.P += D.V * Dt + FVector(0, 0, 0.5f * G * Dt * Dt);
		D.V.Z += G * Dt;
		const FVector L = Object.InverseTransformPositionNoScale(D.P);
		const bool bInPot = L.Size2D() < Pour.PotRadius;
		const float Floor = bInPot ? Pour.Soil : 0.2f;
		if (L.Z <= Floor)
		{
			if (!D.bSplash)
			{
				if (bInPot) ++Splashes; else ++Missed;
				const FVector Hit(D.P.X, D.P.Y, Object.TransformPositionNoScale(FVector(0, 0, Floor)).Z + 0.05f);
				D.Life = 0.f;
				if (FMath::FRand() < 0.45f) for (int32 k = FMath::RandRange(1, 2); k > 0; --k)
					Add(Hit, FVector(FMath::FRandRange(-16.f, 16.f), FMath::FRandRange(-16.f, 16.f), FMath::FRandRange(18.f, 42.f)), FMath::FRandRange(0.09f, 0.15f), 0.13f, true);
			}
			D.Life = FMath::Min(D.Life, 0.f);
			if (D.Life <= 0.f) { Places[i].SetScale3D(FVector::ZeroVector); continue; }
		}
		++Alive;
		// a drop seen during a frame is a short thread along its way
		const float Speed = D.V.Size(), Long = D.bSplash ? D.Size : FMath::Clamp(Speed * 0.017f, D.Size, 3.f);
		Places[i] = FTransform(FRotationMatrix::MakeFromZ(D.V).ToQuat(), D.P - Base, FVector(D.Size, D.Size, Long));
	}
}
