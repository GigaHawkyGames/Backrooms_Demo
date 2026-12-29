#include "BRLocomotion.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/UnrealType.h"
#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

double* UBRLocomotionAnim::Number(const TCHAR* Name) const
{
	const FDoubleProperty* P = FindFProperty<FDoubleProperty>(GetClass(), Name);
	return P ? P->ContainerPtrToValuePtr<double>(const_cast<UBRLocomotionAnim*>(this)) : nullptr;
}

void UBRLocomotionAnim::NativeUpdateAnimation(float Dt)
{
	Super::NativeUpdateAnimation(Dt);
	const ACharacter* C = Cast<ACharacter>(TryGetPawnOwner());
	if (!C) return;
	Velocity = FVector2D(C->GetVelocity());
	Keys = FVector2D(C->GetCharacterMovement()->GetCurrentAcceleration());
	Yaw = C->GetActorRotation().Yaw;

	// --- crouch
	const float H = FMath::Min(Dt, 0.05f), Goal = C->bIsCrouched ? 1.f : 0.f;
	const auto Spring = [H](FVector2f& V, float To, float W, float Z)
	{
		for (int32 i = 0; i < 4; ++i) { V.Y += (W * W * (To - V.X) - 2.f * Z * W * V.Y) * H * 0.25f; V.X += V.Y * H * 0.25f; }
		if (FMath::Abs(To - V.X) < 0.0005f && FMath::Abs(V.Y) < 0.005f) V = FVector2f(To, 0.f);
	};
	// going down the hips lead, getting up the chest leads
	Spring(Hips, Goal, Goal > 0.5f ? 11.5f : 9.f, 0.8f);
	Spring(Spine, Goal, Goal > 0.5f ? 9.f : 10.5f, 0.88f);
	FBRLocomotionProxy& P = GetProxyOnGameThread<FBRLocomotionProxy>();
	P.Delta = H; P.Shape = Crouch; P.Hips = FMath::Max(Hips.X, 0.f); P.Spine = FMath::Max(Spine.X, 0.f);
	const float Speed = Velocity.Size();
	const double* OnStairs = Number(TEXT("StairBlend"));
	const float Stairs = OnStairs ? float(*OnStairs) : 0.f;
	Steps = FMath::FInterpTo(Steps, FMath::Clamp((Speed - 5.f) / 35.f, 0.f, 1.f), H, 12.f);
	P.Steps = Steps * FMath::Clamp(Hips.X, 0.f, 1.f) * (1.f - Stairs);
	const USkeletalMeshComponent* M = C->GetMesh();
	const FTransform W = M->GetComponentTransform();
	P.Move = Speed > 5.f ? W.InverseTransformVectorNoScale(FVector(Velocity, 0.)).GetSafeNormal() : FVector::ZeroVector;
	const FFindFloorResult& F = C->GetCharacterMovement()->CurrentFloor;
	P.Floor = F.bBlockingHit && F.HitResult.ImpactNormal.Z > 0.6f ? W.InverseTransformVectorNoScale(F.HitResult.ImpactNormal) : FVector::UpVector;
	// one foot ahead and one behind only where the floor is flat under both
	float Still = 0.f;
	if (C->bIsCrouched && Speed < 5.f && !C->GetCharacterMovement()->IsFalling() && P.Floor.Z > 0.99f)
	{
		Still = 1.f;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BRCrouch), false, C);
		for (const float S : { 1.f, -1.f })
		{
			FHitResult Hit;
			const FVector At = W.TransformPosition(FVector(S * 13.f, S > 0.f ? Crouch.FrontFoot + 12.f : -Crouch.BackFoot - 4.f, 0.f));
			if (!GetWorld()->LineTraceSingleByChannel(Hit, At + FVector(0, 0, 30), At - FVector(0, 0, 8), ECC_Camera, Q) || FMath::Abs(Hit.ImpactPoint.Z - At.Z) > 2.5f || Hit.bStartPenetrating) Still = 0.f;
		}
	}
	Stance = FMath::FInterpConstantTo(Stance, Still, H, Still > 0.5f ? 1.7f : 4.f);
	P.Stance = Stance;
}

bool FBRLocomotionProxy::Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode)
{
	EvaluateAnimationNode_WithRoot(Output, InRootNode);
	if (Hips > 0.001f || Spine > 0.001f) Bend(Output); else Mean = 0.f;
	return true;
}

void FBRLocomotionProxy::Bend(FPoseContext& Output)
{
	// Space of the mesh: +Y ahead, +X to the left, +Z up
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const int32 Num = Output.Pose.GetNumBones();
	const auto Find = [&Bones](const TCHAR* Name) { const int32 I = Bones.GetPoseBoneIndexForBoneName(Name); return I == INDEX_NONE ? INDEX_NONE : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(I)).GetInt(); };
	const int32 Pelvis = Find(TEXT("pelvis"));
	const int32 Back[] = { Find(TEXT("spine_01")), Find(TEXT("spine_02")), Find(TEXT("spine_03")) }, Neck[] = { Find(TEXT("neck_01")), Find(TEXT("head")) };
	struct FLimb { int32 Up, Low, End, Tip; };
	const FLimb Legs[] = { { Find(TEXT("thigh_l")), Find(TEXT("calf_l")), Find(TEXT("foot_l")), Find(TEXT("ball_l")) }, { Find(TEXT("thigh_r")), Find(TEXT("calf_r")), Find(TEXT("foot_r")), Find(TEXT("ball_r")) } };
	const FLimb Arms[] = { { Find(TEXT("upperarm_l")), Find(TEXT("lowerarm_l")), Find(TEXT("hand_l")), 0 }, { Find(TEXT("upperarm_r")), Find(TEXT("lowerarm_r")), Find(TEXT("hand_r")), 0 } };
	if (Pelvis == INDEX_NONE) return;
	for (const FLimb& L : Legs) if (L.Up < 0 || L.Low < 0 || L.End < 0 || L.Tip < 0) return;

	// pose and reference pose in the space of the mesh; parents always come before their children
	TArray<FTransform, TInlineAllocator<128>> T, Ref;
	T.SetNum(Num); Ref.SetNum(Num);
	const auto Parent = [&Bones](int32 I) { return Bones.GetParentBoneIndex(FCompactPoseBoneIndex(I)).GetInt(); };
	const auto Local = [&Output](int32 I) -> FTransform& { return Output.Pose[FCompactPoseBoneIndex(I)]; };
	for (int32 I = 0; I < Num; ++I)
	{
		const int32 P = Parent(I);
		const FTransform& R = Bones.GetRefPoseTransform(FCompactPoseBoneIndex(I));
		T[I] = P >= 0 ? Local(I) * T[P] : Local(I);
		Ref[I] = P >= 0 ? R * Ref[P] : R;
	}
	const auto Set = [&](int32 I, const FTransform& New)
	{
		const int32 P = Parent(I);
		T[I] = New;
		Local(I) = P >= 0 ? New.GetRelativeTransform(T[P]) : New;
		Local(I).NormalizeRotation();
		for (int32 J = I + 1; J < Num; ++J) if (const int32 Q = Parent(J); Q >= I) T[J] = Local(J) * T[Q];
	};
	const auto Turn = [&](int32 I, const FQuat& Q) { if (I >= 0) Set(I, FTransform(Q * T[I].GetRotation(), T[I].GetLocation(), T[I].GetScale3D())); };
	const auto Lean = [](float Degrees) { return FQuat(FVector(-1, 0, 0), FMath::DegreesToRadians(Degrees)); }; // forward

	const float Height = T[Pelvis].GetLocation().Z;
	Mean = Steps < 0.02f || Mean <= 0.f ? Height : FMath::FInterpTo(Mean, Height, Delta, 2.5f);
	const float Bob = (Height - Mean) * FMath::Clamp(Steps, 0.f, 1.f); // the hips go up and down less than when walking upright
	const float A = Hips, Soft = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Hips, 0.f, 1.f));
	const FTransform Pelvis0 = T[Pelvis];
	struct FLeg { FVector H, K, A, B, A0; FQuat Thigh, Calf, Foot, Ball; float La, Lb, Out; } L[2];
	for (int32 S = 0; S < 2; ++S)
	{
		FLeg& G = L[S];
		G.H = T[Legs[S].Up].GetLocation(); G.K = T[Legs[S].Low].GetLocation(); G.A = T[Legs[S].End].GetLocation(); G.B = T[Legs[S].Tip].GetLocation(); G.A0 = G.A;
		G.Thigh = T[Legs[S].Up].GetRotation(); G.Calf = T[Legs[S].Low].GetRotation(); G.Foot = T[Legs[S].End].GetRotation(); G.Ball = T[Legs[S].Tip].GetRotation();
		G.La = (G.K - G.H).Size(); G.Lb = (G.A - G.K).Size(); G.Out = S == 0 ? 1.f : -1.f;
	}
	const float Size = (L[0].La + L[0].Lb) / 86.7f;

	// --- feet: shorter steps, a little wider; standing still, one ahead and one behind
	for (int32 S = 0; S < 2; ++S)
	{
		FLeg& G = L[S];
		FVector D = Move * FVector::DotProduct(FVector(G.A.X - Pelvis0.GetLocation().X, G.A.Y - Pelvis0.GetLocation().Y, 0), Move) * (Shape.Stride - 1.f) * Steps;
		D.X += G.Out * 2.5f * Size * Soft;
		const float W = FMath::SmoothStep(S == 0 ? 0.f : 0.35f, S == 0 ? 0.65f : 1.f, Stance);
		D.Y += (S == 0 ? Shape.FrontFoot : -Shape.BackFoot) * Size * W;
		D.Z = -(Floor.X * D.X + Floor.Y * D.Y) / FMath::Max(Floor.Z, 0.5f) + 14.f * Size * W * (1.f - W); // the foot is lifted to get there
		const FQuat Q(FVector::UpVector, FMath::DegreesToRadians(-G.Out * (S == 0 ? 5.f : 10.f) * W));
		G.B = G.A + Q.RotateVector(G.B - G.A) + D; G.A += D;
		G.Foot = Q * G.Foot; G.Ball = Q * G.Ball;
	}

	// --- hips and back
	FTransform N = Pelvis0;
	N.AddToTranslation(FVector(0, -Shape.Back * A, -(Shape.Drop - Shape.Rise * Steps) * A) * Size - FVector(0, 0, Bob * 0.6f));
	N.SetRotation(FQuat(FVector::UpVector, FMath::DegreesToRadians(-7.f * Stance)) * Lean(Shape.HipLean * A) * N.GetRotation());
	Set(Pelvis, N);
	for (const int32 I : Back) Turn(I, FQuat(FVector::UpVector, FMath::DegreesToRadians(2.3f * Stance)) * Lean(Shape.BackLean / 3.f * Spine));
	Turn(Neck[0], Lean(-Shape.NeckLift * 0.45f * Spine));
	Turn(Neck[1], Lean(-Shape.NeckLift * 0.55f * Spine));

	// --- legs
	for (int32 S = 0; S < 2; ++S)
	{
		const FLeg& G = L[S];
		const FVector H = T[Legs[S].Up].GetLocation();
		// from the width of the foot, not from its length: when the heel is high the foot points straight down
		FVector Fwd = FVector::CrossProduct(FVector::UpVector, (G.Foot * Ref[Legs[S].End].GetRotation().Inverse()).RotateVector(FVector(1, 0, 0)));
		Fwd.Z = 0; Fwd = Fwd.GetSafeNormal(UE_SMALL_NUMBER, FVector(0, 1, 0));
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Fwd); // axis that lifts the heel
		// hinges of the knee as the bones carry them
		const FVector HingeRef(-1, 0, 0);
		const FVector Hinge0 = (G.Thigh * Ref[Legs[S].Up].GetRotation().Inverse()).RotateVector(HingeRef), Hinge1 = (G.Calf * Ref[Legs[S].Low].GetRotation().Inverse()).RotateVector(HingeRef);
		FVector Ankle = G.A, K = G.K;
		float Heel = 0.f;
		for (int32 Pass = 0; Pass < 4; ++Pass)
		{
			const FVector E = Ankle - H;
			const float Reach = FMath::Clamp(float(E.Size()), 12.f, (G.La + G.Lb) * 0.9995f);
			const FVector Dir = E.GetSafeNormal();
			// direction of the knee: the one of the walk, more and more ahead and outside
			FVector Was = FVector::CrossProduct(Hinge0, (G.A0 - G.H).GetSafeNormal()) * -1.f;
			if (Was.Y < 0.f) Was = -Was;
			FVector Pole = FMath::Lerp(Was.GetSafeNormal(), (Fwd + FVector(G.Out * Shape.Knees, 0, 0)).GetSafeNormal(), Soft);
			Pole = (Pole - Dir * FVector::DotProduct(Pole, Dir)).GetSafeNormal(UE_SMALL_NUMBER, Fwd);
			const float X = (G.La * G.La - G.Lb * G.Lb + Reach * Reach) / (2.f * Reach);
			K = H + Dir * X + Pole * FMath::Sqrt(FMath::Max(G.La * G.La - X * X, 0.f));
			// the shin leans over the foot: what the ankle cannot bend lifts the heel around the ball of the foot
			const FVector Shin = K - Ankle, Sole = Ankle - G.B;
			const float Tilt = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Shin, Fwd), Shin.Z));
			const float Raised = FMath::RadiansToDegrees(FMath::Atan2(Sole.Z, -FVector::DotProduct(Sole, Fwd))) - 27.3f;
			Heel = FMath::Clamp(Heel + (Tilt - FMath::Max(Raised, 0.f) - Shape.Ankle) * 0.8f * Soft, 0.f, 52.f);
			Ankle = G.B + FQuat(Side, FMath::DegreesToRadians(Heel)).RotateVector(G.A - G.B);
		}
		// last solution with the final ankle
		{
			const FVector E = Ankle - H, Dir = E.GetSafeNormal();
			const float Reach = FMath::Clamp(float(E.Size()), 12.f, (G.La + G.Lb) * 0.9995f);
			FVector Pole = K - H; Pole = (Pole - Dir * FVector::DotProduct(Pole, Dir)).GetSafeNormal(UE_SMALL_NUMBER, Fwd);
			const float X = (G.La * G.La - G.Lb * G.Lb + Reach * Reach) / (2.f * Reach);
			K = H + Dir * X + Pole * FMath::Sqrt(FMath::Max(G.La * G.La - X * X, 0.f));
			Ankle = H + Dir * Reach;
			const FVector Plane = FVector::CrossProduct(K - H, Ankle - K).GetSafeNormal(UE_SMALL_NUMBER, Hinge0);
			const auto Basis = [](const FVector& Along, const FVector& Around) { return FRotationMatrix::MakeFromXZ(Along, Around).ToQuat(); };
			const FVector H0 = FMath::Lerp(Hinge0, Plane, Soft).GetSafeNormal(), H1 = FMath::Lerp(Hinge1, Plane, Soft).GetSafeNormal();
			const FQuat Thigh = Basis(K - H, H0) * Basis(G.K - G.H, Hinge0).Inverse() * G.Thigh, Calf = Basis(Ankle - K, H1) * Basis(G.A0 - G.K, Hinge1).Inverse() * G.Calf;
			Set(Legs[S].Up, FTransform(Thigh, H, T[Legs[S].Up].GetScale3D()));
			Set(Legs[S].Low, FTransform(Calf, T[Legs[S].Low].GetLocation(), T[Legs[S].Low].GetScale3D()));
			Set(Legs[S].End, FTransform(FQuat(Side, FMath::DegreesToRadians(Heel)) * G.Foot, T[Legs[S].End].GetLocation(), T[Legs[S].End].GetScale3D()));
			Set(Legs[S].Tip, FTransform(G.Ball, T[Legs[S].Tip].GetLocation(), T[Legs[S].Tip].GetScale3D())); // the toes stay on the floor
		}
	}

	// --- arms: they hang from the leaning chest, elbows bent, hands above the thighs
	for (int32 S = 0; S < 2; ++S)
	{
		if (Arms[S].Up < 0 || Arms[S].Low < 0 || Arms[S].End < 0) continue;
		const float Out = S == 0 ? 1.f : -1.f;
		Turn(Arms[S].Up, FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-Out * 5.f * Spine)) * Lean(-(Shape.HipLean + Shape.BackLean) * 0.55f * Spine));
		const FVector U = Ref[Arms[S].Low].GetLocation() - Ref[Arms[S].Up].GetLocation(), F = Ref[Arms[S].End].GetLocation() - Ref[Arms[S].Low].GetLocation();
		const FVector Axis = (T[Arms[S].Up].GetRotation() * Ref[Arms[S].Up].GetRotation().Inverse()).RotateVector(FVector::CrossProduct(U, F).GetSafeNormal());
		Turn(Arms[S].Low, FQuat(Axis, FMath::DegreesToRadians((Shape.Elbows + (S == 0 ? 6.f : 0.f) * Stance) * Spine)));
	}
}

void UBRLocomotionAnim::NativeThreadSafeUpdateAnimation(float Dt)
{
	Super::NativeThreadSafeUpdateAnimation(Dt);
	double* Direction = Number(TEXT("Direction"));
	if (!Direction) return;
	const float Speed = Velocity.Size();
	// shorter steps need a faster rhythm, or the feet would slide
	if (double* Rate = Number(TEXT("Speed"))) *Rate /= FMath::Lerp(1.f, Crouch.Stride, GetProxyOnAnyThread<FBRLocomotionProxy>().Steps);
	if (Speed < 8.f) { bMoving = false; Hold = 0.f; *Direction = Now; return; }
	const auto Angle = [this](const FVector2D& V) { return FRotator::NormalizeAxis(FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)) - Yaw); };
	Raw = Angle(Velocity);
	float Want = Raw;
	if (!Keys.IsNearlyZero(1.0))
	{
		const float Lag = FMath::FindDeltaAngleDegrees(Raw, Angle(Keys));
		if (FMath::Abs(Lag) < 70.f) Want = FRotator::NormalizeAxis(Raw + Lag * FollowKeys);
	}
	// front half or back half, with a margin so that it does not flicker in the middle
	const float Side = Want < 0.f ? -1.f : 1.f, Abs = FMath::Abs(Want), Mid = 0.5f * (SideLimit + BackLimit);
	Asked = (bBack ? Abs < Mid - 8.f : Abs > Mid + 8.f) ? Asked + Dt : 0.f;
	if (Asked > CrossDelay || !bMoving && Asked > 0.f) { bBack = !bBack; Asked = 0.f; }
	if (!bBack && Abs > SideLimit) Want = Side * SideLimit;
	if (bBack && Abs < BackLimit) Want = Side * BackLimit;
	if (!bMoving) { bMoving = true; Now = Want; }
	const float Left = FMath::FindDeltaAngleDegrees(Now, Want);
	if (FMath::Abs(Left) > 125.f)
	{
		// reversal: wait for the moment the body is almost still
		Hold += Dt;
		if (Speed < 70.f || Hold > 0.12f) { Now = Want; Hold = 0.f; }
	}
	else
	{
		Hold = 0.f;
		const float Step = Left * (1.f - FMath::Exp(-Smooth * Dt));
		const bool bCrossing = FMath::Abs(Now) > SideLimit + 0.5f && FMath::Abs(Now + Step) < BackLimit - 0.5f || (FMath::Abs(Now) <= SideLimit + 0.5f) != (FMath::Abs(Now + Step) <= SideLimit + 0.5f);
		const float Rate = (bCrossing ? CrossRate : MaxRate) * Dt;
		Now = FRotator::NormalizeAxis(Now + FMath::Clamp(Step, -Rate, Rate));
	}
	*Direction = Now;
}
