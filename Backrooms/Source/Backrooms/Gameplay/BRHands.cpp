#include "BRHands.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "ReferenceSkeleton.h"
#include "Sound/SoundBase.h"

namespace BRHands
{
	/** Writes a finished pose. Same steps as USkeletalMeshComponent::ApplyEditedComponentSpaceTransforms, which only exists in the editor. */
	struct FBody : public USkeletalMeshComponent
	{
		void Commit()
		{
			bNeedToFlipSpaceBaseBuffers = true;
			bHasValidBoneTransform = false;
			FlipEditableSpaceBases();
			bHasValidBoneTransform = true;
			MarkRenderDynamicDataDirty();
			for (auto& F : GetFollowerPoseComponents()) if (F.IsValid()) F->UpdateFollowerComponent();
		}
	};

	/** Smooth curve through the keys, without overshoot (Fritsch-Carlson) */
	static double Tangent(double D0, double D1, double H0, double H1)
	{
		if (D0 * D1 <= 0.0) return 0.0;
		const double W1 = 2 * H1 + H0, W2 = H1 + 2 * H0;
		return (W1 + W2) / (W1 / D0 + W2 / D1);
	}
	static FVector Curve(const FVector* P, const double* T, double Now)
	{
		const double H = FMath::Max(T[2] - T[1], 1e-4), S = FMath::Clamp((Now - T[1]) / H, 0.0, 1.0);
		FVector Out;
		for (int32 i = 0; i < 3; ++i)
		{
			const double D = (P[2][i] - P[1][i]) / H;
			const double H0 = T[1] - T[0], H1 = T[3] - T[2];
			const double M1 = H0 > 1e-4 ? Tangent((P[1][i] - P[0][i]) / H0, D, H0, H) : 0.0;
			const double M2 = H1 > 1e-4 ? Tangent(D, (P[3][i] - P[2][i]) / H1, H, H1) : 0.0;
			const double S2 = S * S, S3 = S2 * S;
			Out[i] = (2 * S3 - 3 * S2 + 1) * P[1][i] + (S3 - 2 * S2 + S) * H * M1 + (3 * S2 - 2 * S3) * P[2][i] + (S3 - S2) * H * M2;
		}
		return Out;
	}
	static FQuat Between(const FVector& A, const FVector& B) { return FQuat::FindBetweenNormals(A.GetSafeNormal(), B.GetSafeNormal()); }
}

// ================================================================ Fingers
namespace BRHands
{
	static FQuat Turn(const FVector& Degrees) { return FQuat::MakeFromRotationVector(Degrees * (PI / 180.0)); }
	static FVector Degrees(FQuat Q) { Q.EnforceShortestArcWith(FQuat::Identity); return Q.ToRotationVector() * (180.0 / PI); }
	/** Hinge of the thumb in the space of the palm (X = fingers, Z = back of the hand) */
	static FVector ThumbAxis(bool bRight) { return FVector(bRight ? 0.9 : -0.9, 0.45, 0).GetSafeNormal(); }
}

void FBRFingers::Expand(bool bRight, FVector (&Out)[15]) const
{
	if (IsExact()) { for (int32 i = 0; i < 15; ++i) Out[i] = Joints[i]; return; }
	const float Bend[5] = { Thumb, Index, Middle, Ring, Pinky };
	const float K[3] = { 1.05f, 1.05f, 0.7f };
	for (int32 f = 1; f < 5; ++f) for (int32 j = 0; j < 3; ++j) Out[f * 3 + j] = FVector(0, Bend[f] * K[j], 0);
	FQuat Acc = BRHands::Turn(FVector(bRight ? ThumbIn : -ThumbIn, 0, 0));
	for (int32 j = 0; j < 3; ++j)
	{
		const FQuat New = BRHands::Turn(BRHands::ThumbAxis(bRight) * Thumb * K[j]) * Acc;
		Out[j] = BRHands::Degrees(j ? Acc.Inverse() * New : New);
		Acc = New;
	}
}

void FBRFingers::AddBend(int32 Finger, float Deg, bool bRight)
{
	if (!IsExact()) { float FBRFingers::* const M[5] = { &FBRFingers::Thumb, &FBRFingers::Index, &FBRFingers::Middle, &FBRFingers::Ring, &FBRFingers::Pinky }; this->*M[Finger] += Deg; return; }
	const FVector Axis = Finger ? FVector(0, 1, 0) : BRHands::ThumbAxis(bRight);
	for (int32 j = 1; j < 3; ++j) Joints[Finger * 3 + j] += Axis * Deg;
}

FBRFingers FBRFingers::Mix(const FBRFingers& A, const FBRFingers& B, float S, bool bRight)
{
	FBRFingers R;
	if (A.IsExact() || B.IsExact())
	{
		FVector X[15], Y[15]; A.Expand(bRight, X); B.Expand(bRight, Y);
		R.Joints.SetNum(15);
		for (int32 i = 0; i < 15; ++i) R.Joints[i] = FMath::Lerp(X[i], Y[i], S);
		return R;
	}
	for (float FBRFingers::* M : { &FBRFingers::Thumb, &FBRFingers::Index, &FBRFingers::Middle, &FBRFingers::Ring, &FBRFingers::Pinky, &FBRFingers::ThumbIn }) R.*M = FMath::Lerp(A.*M, B.*M, S);
	return R;
}

// ================================================================ Playing
void UBRHandsComponent::Play(UBRHandAnim* Anim, AActor* InObject, AActor* InTool, USoundAttenuation* InAttenuation)
{
	Stop();
	if (!Anim) return;
	Current = Anim; Object = InObject; Tool = InTool; SoundAttenuation = InAttenuation; Time = 0.f;
	Played.Init(false, Anim->Sounds.Num());
	Loops.SetNum(Anim->Sounds.Num());
	for (const FBRHandProp& P : Anim->Props)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		M->SetMobility(EComponentMobility::Movable);
		M->SetStaticMesh(P.Mesh);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetVisibility(false);
		M->RegisterComponent();
		PropMeshes.Add(M);
	}
	if (Anim->Water.Prop >= 0 && Anim->Water.Drop && InObject)
	{
		if (!Water) { Water = NewObject<UBRPourComponent>(GetOwner(), NAME_None, RF_Transient); Water->RegisterComponent(); }
		Water->Begin(Anim->Water, InObject->GetActorTransform(), InAttenuation);
	}
}

void UBRHandsComponent::Stop()
{
	for (UStaticMeshComponent* M : PropMeshes) if (M) M->DestroyComponent();
	for (UAudioComponent* A : Loops) if (A) A->FadeOut(0.15f, 0.f);
	PropMeshes.Reset(); Loops.Reset();
	Current = nullptr; Time = 0.f;
}

bool UBRHandsComponent::GetLook(FVector& Point) const
{
	if (!Current || !Object.IsValid() || Current->Look.Num() == 0) return false;
	const TArray<FBRLookKey>& K = Current->Look;
	int32 i = 0;
	while (i + 1 < K.Num() && Time >= K[i + 1].Time) ++i;
	const FBRLookKey& A = K[i], &B = K[FMath::Min(i + 1, K.Num() - 1)];
	Point = Object->GetActorTransform().TransformPosition(FMath::Lerp(A.Point, B.Point, FMath::SmoothStep(A.Time, FMath::Max(B.Time, A.Time + 0.01f), Time)));
	return true;
}

// ================================================================ Keys
FTransform UBRHandsComponent::Resolve(const FBRHandKey& K, bool bRight, bool bHand, const TArray<FTransform>& PropsNow) const
{
	FTransform Base;
	switch (K.Space)
	{
	case EBRHandSpace::Rest: return bHand ? Rest[bRight ? 1 : 0] : K.At * ViewNow;
	case EBRHandSpace::View: Base = ViewNow; break;
	case EBRHandSpace::Actor: if (Object.IsValid()) Base = Object->GetActorTransform(); break;
	case EBRHandSpace::Tool: if (Tool.IsValid()) Base = Tool->GetActorTransform(); break;
	case EBRHandSpace::Prop: if (PropsNow.IsValidIndex(K.Prop)) { Base = PropsNow[K.Prop]; if (bHand) Base.SetScale3D(FVector::OneVector); } break;
	}
	return K.At * Base;
}

void UBRHandsComponent::Sample(const TArray<FBRHandKey>& Keys, bool bRight, bool bHand, const TArray<FTransform>& PropsNow, FTransform& Out, FBRFingers& Fingers, float& Weight) const
{
	if (Keys.Num() == 0) { Weight = 0.f; return; }
	int32 i = 0;
	while (i + 1 < Keys.Num() && Time >= Keys[i + 1].Time) ++i;
	const int32 I[4] = { FMath::Max(i - 1, 0), i, FMath::Min(i + 1, Keys.Num() - 1), FMath::Min(i + 2, Keys.Num() - 1) };
	FVector P[4], R[4]; double T[4]; FQuat Q1 = FQuat::Identity; FVector S1, S2;
	FTransform X[4];
	for (int32 k = 0; k < 4; ++k) { X[k] = Resolve(Keys[I[k]], bRight, bHand, PropsNow); T[k] = Keys[I[k]].Time; P[k] = X[k].GetLocation(); }
	Q1 = X[1].GetRotation(); S1 = X[1].GetScale3D(); S2 = X[2].GetScale3D();
	for (int32 k = 0; k < 4; ++k)
	{
		FQuat D = Q1.Inverse() * X[k].GetRotation();
		D.EnforceShortestArcWith(FQuat::Identity);
		R[k] = D.ToRotationVector();
	}
	Out.SetLocation(BRHands::Curve(P, T, Time));
	Out.SetRotation((Q1 * FQuat::MakeFromRotationVector(BRHands::Curve(R, T, Time))).GetNormalized());
	const float S = T[2] > T[1] ? FMath::SmoothStep(float(T[1]), float(T[2]), Time) : 0.f;
	Out.SetScale3D(FMath::Lerp(S1, S2, S));
	const FBRHandKey& A = Keys[I[1]], &B = Keys[I[2]];
	// a key at rest has no fingers of its own: it takes the ones of its neighbour, and the weight brings them back
	const bool bA = A.Space == EBRHandSpace::Rest, bB = B.Space == EBRHandSpace::Rest;
	if (bA && !bB) Fingers = B.Fingers; else if (bB && !bA) Fingers = A.Fingers;
	else Fingers = FBRFingers::Mix(A.Fingers, B.Fingers, S, bRight);
	Weight = FMath::Lerp(bA ? 0.f : 1.f, bB ? 0.f : 1.f, S);
}

// ================================================================ Arms
void UBRHandsComponent::Cache(USkeletalMesh* Mesh)
{
	Cached = Mesh;
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	TArray<FTransform> C = Ref.GetRefBonePose();
	for (int32 i = 1; i < C.Num(); ++i) C[i] = C[i] * C[Ref.GetParentIndex(i)];
	Straight.Reset(); Bent.Reset();
	const TCHAR* Bones[3] = { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03") };
	for (int32 k = 0; k < 3; ++k) Back[k] = Ref.FindBoneIndex(Bones[k]);
	Head = Ref.FindBoneIndex(TEXT("head"));
	for (int32 s = 0; s < 2; ++s)
	{
		FArm& A = Arms[s];
		const FString E = s ? TEXT("_r") : TEXT("_l");
		const auto Find = [&](const FString& N) { return Ref.FindBoneIndex(FName(*(N + E))); };
		A.Clavicle = Find(TEXT("clavicle")); A.Upper = Find(TEXT("upperarm")); A.Lower = Find(TEXT("lowerarm")); A.Hand = Find(TEXT("hand"));
		A.bOk = A.Clavicle >= 0 && A.Upper >= 0 && A.Lower >= 0 && A.Hand >= 0;
		const TCHAR* Names[] = { TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
		for (int32 f = 0; f < 5; ++f) for (int32 j = 0; j < 3; ++j) { A.Finger[f][j] = Find(FString::Printf(TEXT("%s_0%d"), Names[f], j + 1)); A.bOk &= A.Finger[f][j] >= 0; }
		if (!A.bOk) continue;
		// palm frame measured on the bind pose: X = fingers, Z = back of the hand
		const FVector H = C[A.Hand].GetLocation(), M = C[A.Finger[2][0]].GetLocation(), X = (M - H).GetSafeNormal();
		const FVector Across = C[A.Finger[1][0]].GetLocation() - C[A.Finger[4][0]].GetLocation(); // pinky -> index
		const FVector Z = (s ? FVector::CrossProduct(Across, X) : FVector::CrossProduct(X, Across)).GetSafeNormal();
		A.Palm = C[A.Hand].GetRotation().Inverse() * FRotationMatrix::MakeFromXZ(X, Z).ToQuat();
		A.PalmOffset = (M - H).Size() * 0.85f;
	}
}

void UBRHandsComponent::Solve(TArray<FTransform>& Pose, const FReferenceSkeleton& Ref, const FArm& A, bool bRight, const FTarget& T, const FTransform& BodyWorld)
{
	const TArray<FTransform> Old = Pose;
	const auto Local = [&](int32 B) { return Old[B].GetRelativeTransform(Old[Ref.GetParentIndex(B)]); };
	// hand bone wanted, in component space
	const FTransform Palm(T.Palm.GetRotation(), T.Palm.GetLocation());
	const FQuat HandQ = BodyWorld.InverseTransformRotation(Palm.GetRotation() * A.Palm.Inverse()).GetNormalized();
	const FVector HandP = BodyWorld.InverseTransformPosition(Palm.GetLocation()) - HandQ.RotateVector(A.Palm.RotateVector(FVector::ForwardVector)) * A.PalmOffset;

	// shoulder follows a little
	const FVector C0 = Old[A.Clavicle].GetLocation(), S0 = Old[A.Upper].GetLocation();
	const FQuat Full = BRHands::Between(S0 - C0, HandP - C0);
	FVector Axis; float Angle; Full.ToAxisAndAngle(Axis, Angle);
	const FQuat Clav = FQuat(Axis, FMath::Min(Angle * 0.18f, 0.32f));
	Pose[A.Clavicle].SetRotation(Clav * Old[A.Clavicle].GetRotation());
	FVector S = C0 + Clav.RotateVector(S0 - C0);
	const double L1 = (Old[A.Lower].GetLocation() - S0).Size(), L2 = (Old[A.Hand].GetLocation() - Old[A.Lower].GetLocation()).Size(), Max = (L1 + L2) * 0.985;
	double D = (HandP - S).Size();
	Missed = FMath::Max(Missed, float(D - Max));
	// out of reach: the shoulder, which is never seen in first person, gives the difference
	if (D > Max) { S += (HandP - S).GetSafeNormal() * FMath::Min(D - Max, 22.0); D = (HandP - S).Size(); }
	D = FMath::Clamp(D, FMath::Abs(L1 - L2) + 1.0, Max);
	const FVector U = (HandP - S).GetSafeNormal();
	// elbow: down, a bit to the outside. Component space of the mesh: X = left of the body... taken from the shoulders themselves
	const FVector Out = (S0 - C0).GetSafeNormal();
	FVector Pole = FVector(0, 0, -1.0 + T.Elbow) + Out * (0.55 + T.Elbow);
	Pole = (Pole - U * (Pole | U)).GetSafeNormal();
	const double X = (L1 * L1 - L2 * L2 + D * D) / (2 * D), Y = FMath::Sqrt(FMath::Max(L1 * L1 - X * X, 0.0));
	const FVector Elbow = S + U * X + Pole * Y, End = S + U * D;

	// keep the skin as untwisted as possible: rotate the current segments onto the new ones, including the bend plane
	const auto Frame = [](const FVector& Dir, const FVector& Bend) { return FRotationMatrix::MakeFromXZ(Dir, Bend).ToQuat(); };
	FVector OldBend = Old[A.Lower].GetLocation() - (S0 + Old[A.Hand].GetLocation()) * 0.5;
	if (OldBend.SizeSquared() < 0.05) OldBend = Pole;
	const FQuat QU = Frame(Elbow - S, Pole) * Frame(Old[A.Lower].GetLocation() - S0, OldBend).Inverse();
	FQuat QL = Frame(End - Elbow, Pole) * Frame(Old[A.Hand].GetLocation() - Old[A.Lower].GetLocation(), OldBend).Inverse();
	// most of the twist of the wrist goes to the forearm
	const FVector Fore = (End - Elbow).GetSafeNormal();
	const FQuat Natural = QL * Old[A.Hand].GetRotation();
	FQuat Twist, Swing; FQuat Rel = HandQ * Natural.Inverse(); Rel.EnforceShortestArcWith(FQuat::Identity); Rel.ToSwingTwist(Fore, Swing, Twist);
	Twist.EnforceShortestArcWith(FQuat::Identity);
	FVector TA; float Tw; Twist.ToAxisAndAngle(TA, Tw); if (Tw > PI) Tw -= 2 * PI;
	QL = FQuat(TA, Tw * 0.6f) * QL;

	const float W = FMath::Clamp(T.Weight, 0.f, 1.f);
	Pose[A.Upper] = FTransform(FQuat::Slerp(Old[A.Upper].GetRotation(), QU * Old[A.Upper].GetRotation(), W), FMath::Lerp(S0, S, W), Old[A.Upper].GetScale3D());
	Pose[A.Clavicle].SetRotation(FQuat::Slerp(Old[A.Clavicle].GetRotation(), Pose[A.Clavicle].GetRotation(), W));
	Pose[A.Lower] = FTransform(FQuat::Slerp(Old[A.Lower].GetRotation(), QL * Old[A.Lower].GetRotation(), W), FMath::Lerp(Old[A.Lower].GetLocation(), Elbow, W), Old[A.Lower].GetScale3D());
	Pose[A.Hand] = FTransform(FQuat::Slerp(Old[A.Hand].GetRotation(), HandQ, W), FMath::Lerp(Old[A.Hand].GetLocation(), End, W), Old[A.Hand].GetScale3D());

	// fingers: bind pose + bend of each joint around the axis across the palm
	const TArray<FTransform>& Bind = Ref.GetRefBonePose();
	FVector Turns[15]; T.Fingers.Expand(bRight, Turns);
	for (int32 f = 0; f < 5; ++f)
	{
		FQuat Acc = FQuat::Identity; // rotation accumulated along the finger, in the space of the hand
		FTransform InHand = FTransform::Identity;
		for (int32 j = 0; j < 3; ++j)
		{
			const int32 B = A.Finger[f][j];
			// bind transform of the joint in hand space, without any bend
			const FTransform NewBind = Bind[B] * (j == 0 ? FTransform::Identity : InHand);
			InHand = NewBind;
			Acc = Acc * BRHands::Turn(A.Palm.RotateVector(Turns[f * 3 + j]));
			// position: parent joint already bent
			const FTransform Parent = j == 0 ? Pose[A.Hand] : Pose[A.Finger[f][j - 1]];
			const FVector Loc = Parent.TransformPosition(Bind[B].GetLocation());
			const FTransform Curved((Pose[A.Hand].GetRotation() * Acc * NewBind.GetRotation()).GetNormalized(), Loc, Old[B].GetScale3D());
			const FTransform Free = Local(B) * Parent;
			Pose[B] = FTransform(FQuat::Slerp(Free.GetRotation(), Curved.GetRotation(), W), FMath::Lerp(Free.GetLocation(), Loc, W), Old[B].GetScale3D());
		}
	}
}

void UBRHandsComponent::Bend(TArray<FTransform>& Pose, const FReferenceSkeleton& Ref, const FTransform& W) const
{
	// around the direction the player looks at, on the floor
	const FVector Ahead = W.InverseTransformVectorNoScale(FRotationMatrix(FRotator(0, ViewNow.Rotator().Yaw, 0)).GetUnitAxis(EAxis::X)).GetSafeNormal();
	TArray<uint8> Above; Above.SetNumZeroed(Pose.Num());
	for (int32 k = 0; k < 3; ++k)
	{
		const int32 B = Back[k];
		if (B < 0) continue;
		const FQuat Q(Ahead, FMath::DegreesToRadians(-Lean / 3.f)); // counted against the clock when seen from ahead
		const FVector At = Pose[B].GetLocation();
		FMemory::Memzero(Above.GetData(), Above.Num());
		for (int32 i = B; i < Pose.Num(); ++i)
		{
			Above[i] = i == B || (Ref.GetParentIndex(i) >= 0 && Above[Ref.GetParentIndex(i)]);
			if (Above[i]) Pose[i] = FTransform((Q * Pose[i].GetRotation()).GetNormalized(), At + Q.RotateVector(Pose[i].GetLocation() - At), Pose[i].GetScale3D());
		}
	}
}

void UBRHandsComponent::Update(USkeletalMeshComponent* Body, const FTransform& View, float DeltaSeconds)
{
	USkeletalMesh* Mesh = Body ? Body->GetSkeletalMeshAsset() : nullptr;
	if (!Mesh || Body->GetComponentSpaceTransforms().Num() != Mesh->GetRefSkeleton().GetNum()) { Wanted[0] = Wanted[1] = FTarget(); return; }
	if (Cached.Get() != Mesh) Cache(Mesh);
	ViewNow = View; Missed = 0.f;
	const FTransform W = Body->GetComponentTransform();
	const TArray<FTransform>& Now = Body->GetComponentSpaceTransforms();
	for (int32 s = 0; s < 2; ++s) if (Arms[s].bOk)
	{
		const FTransform H = Now[Arms[s].Hand] * W;
		const FQuat Q = H.GetRotation() * Arms[s].Palm;
		Rest[s] = FTransform(Q, H.GetLocation() + Q.GetForwardVector() * Arms[s].PalmOffset);
	}
	if (Current)
	{
		Time = FMath::Min(Time + DeltaSeconds, Current->Duration);
		TArray<FTransform> P;
		FBRFingers None; float Unused;
		for (int32 i = 0; i < Current->Props.Num(); ++i)
		{
			const FBRHandProp& Prop = Current->Props[i];
			FTransform T = FTransform::Identity;
			Sample(Prop.Keys, false, false, P, T, None, Unused);
			P.Add(T);
			if (!PropMeshes.IsValidIndex(i) || !PropMeshes[i]) continue;
			PropMeshes[i]->SetWorldTransform(T);
			PropMeshes[i]->SetVisibility(Time >= Prop.From && (Prop.To <= 0.f || Time < Prop.To));
		}
		for (int32 s = 0; s < 2; ++s)
		{
			FTarget T;
			Sample(s ? Current->Right : Current->Left, s == 1, true, P, T.Palm, T.Fingers, T.Weight);
			T.Elbow = Current->Elbow * T.Weight;
			Wanted[s] = T;
		}
		if (Water && P.IsValidIndex(Current->Water.Prop)) Water->Advance(P[Current->Water.Prop], true, DeltaSeconds);
		for (int32 i = 0; i < Current->Sounds.Num(); ++i)
		{
			const FBRHandSound& S = Current->Sounds[i];
			if (!Played[i] && Time >= S.Time && S.Sound)
			{
				Played[i] = true;
				USceneComponent* At = PropMeshes.IsValidIndex(S.Prop) ? static_cast<USceneComponent*>(PropMeshes[S.Prop]) : nullptr;
				UAudioComponent* A = At ? UGameplayStatics::SpawnSoundAttached(S.Sound, At, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, S.Volume, 1.f, 0.f, SoundAttenuation)
					: UGameplayStatics::SpawnSound2D(this, S.Sound, S.Volume);
				if (S.End > S.Time) Loops[i] = A;
			}
			if (S.End > S.Time && Time >= S.End && Loops[i]) { Loops[i]->FadeOut(0.18f, 0.f); Loops[i] = nullptr; }
		}
	}
	else if (Water && Water->GetDropsInAir() + Water->GetFlow() > 0.f) Water->Advance(FTransform(FVector(0, 0, 1e4)), false, DeltaSeconds);
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	const bool bArms = (Wanted[0].Weight > 0.001f && Arms[0].bOk) || (Wanted[1].Weight > 0.001f && Arms[1].bOk), bLean = FMath::Abs(Lean) > 0.05f && Back[0] >= 0;
	USkeletalMeshComponent* Copy = Twin.Get();
	if (bArms || bLean || Copy)
	{
		TArray<FTransform> Pose = Now;
		if (bLean)
		{
			const int32 B = Back[2] >= 0 ? Back[2] : Back[0];
			if (Bent.Num() == Pose.Num() && Bent[B].Equals(Pose[B], 1e-5)) Pose = Straight; else Straight = Pose;
			Bend(Pose, Ref, W);
			Bent = Pose;
		}
		else Bent.Reset();
		if (Head >= 0) HeadAt = Pose[Head].GetLocation();
		const TArray<FTransform> Before = Copy ? Pose : TArray<FTransform>();
		for (int32 s = 0; s < 2; ++s) if (Wanted[s].Weight > 0.001f && Arms[s].bOk) Solve(Pose, Ref, Arms[s], s == 1, Wanted[s], W);
		if (Copy && Copy->GetEditableComponentSpaceTransforms().Num() == Pose.Num())
		{
			// an arm that holds the camcorder is behind the lens: here it goes behind the back, where the player cannot see it, and the shoulder stays whole
			TArray<FTransform> Own = Before;
			const FRotationMatrix Way(FRotator(0, View.Rotator().Yaw, 0));
			const FVector Ahead = Way.GetUnitAxis(EAxis::X), Side = Way.GetUnitAxis(EAxis::Y);
			for (int32 s = 0; s < 2; ++s)
			{
				if (!Arms[s].bOk) continue;
				if (s == 0 && bTwinLeft) { if (Wanted[0].Weight > 0.001f) Solve(Own, Ref, Arms[0], false, Wanted[0], W); continue; }
				const float Sign = s ? 1.f : -1.f;
				FTarget T;
				T.Weight = 1.f; T.Fingers = Wanted[s].Fingers;
				T.Palm = FTransform(FRotationMatrix::MakeFromXZ(FVector(0, 0, -1) - Ahead * 0.3f, Side * Sign).ToQuat(), W.TransformPosition(Own[Arms[s].Upper].GetLocation()) + FVector(0, 0, -46.f) - Ahead * 21.f - Side * Sign * 7.f);
				Solve(Own, Ref, Arms[s], s == 1, T, W);
			}
			Copy->GetEditableComponentSpaceTransforms() = MoveTemp(Own);
			static_cast<BRHands::FBody*>(Copy)->Commit();
		}
		Body->GetEditableComponentSpaceTransforms() = MoveTemp(Pose);
		static_cast<BRHands::FBody*>(Body)->Commit();
	}
	else if (Head >= 0) HeadAt = Now[Head].GetLocation();
	Wanted[0] = Wanted[1] = FTarget();
	Lean = 0.f;
}
