#include "BRChapter.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimSequenceBase.h"
#include "BRDialogueComponent.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundCue.h"
#include "Sound/SoundNodeModulator.h"
#include "Sound/SoundNodeRandom.h"
#include "Sound/SoundNodeWavePlayer.h"
#include "Materials/MaterialInterface.h"

#define LOCTEXT_NAMESPACE "BRChapter"

// ================================================================ Head
UBRHeadComponent::UBRHeadComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCanEverAffectNavigation(false);
	bCastHiddenShadow = true;
	bUseBoundsFromLeaderPoseComponent = true;
}

void UBRHeadComponent::OnRegister()
{
	Super::OnRegister();
	if (USkeletalMeshComponent* Leader = Cast<USkeletalMeshComponent>(GetAttachParent())) SetLeaderPoseComponent(Leader, true);
}

void UBRHeadComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* F)
{
	Super::TickComponent(DeltaTime, TickType, F);
	USkeletalMeshComponent* Leader = Cast<USkeletalMeshComponent>(GetAttachParent());
	if (Leader && LeaderMesh != Leader->GetSkeletalMeshAsset()) { LeaderMesh = Leader->GetSkeletalMeshAsset(); SetLeaderPoseComponent(Leader, true); } // the character changed clothes
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Leader || !Cam) return;
	const bool bInside = FVector::DistSquared(Cam->GetCameraLocation(), Leader->GetBoneLocation(TEXT("head"))) < FMath::Square(HideDistance);
	// the own head: only the eyes of the player do not see it, so it still shows in mirrors and in the shadow. Any other head disappears
	const bool bOwn = Cam->GetViewTarget() == GetOwner();
	if (bInside && bOwn)
	{
		if (!bOutOfOwnSight && !bOwnerNoSee) { SetOwnerNoSee(true); bOutOfOwnSight = true; MirrorSkin(true); }
	}
	else if (bOutOfOwnSight) { SetOwnerNoSee(false); bOutOfOwnSight = false; MirrorSkin(false); }
	const bool bHide = bInside && !bOwn;
	if (bHide != bHiddenInGame) SetHiddenInGame(bHide);
}

void UBRHeadComponent::MirrorSkin(bool bOn)
{
	// ray traced reflections let too much light through the skin (red patches). Only in the mirror: the materials themselves stay as they are
	if (!bOn)
	{
		for (const TPair<int32, TObjectPtr<UMaterialInterface>>& P : Skin) SetMaterial(P.Key, P.Value);
		Skin.Reset();
		return;
	}
	if (!MirrorSkinMaterial) return;
	for (int32 i = 0; i < GetNumMaterials(); ++i)
	{
		UMaterialInterface* M = GetMaterial(i);
		if (!M || !M->GetShadingModels().HasShadingModel(MSM_PreintegratedSkin)) continue;
		UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(MirrorSkinMaterial, this);
		D->K2_CopyMaterialInstanceParameters(M); // same textures and values, simpler skin
		Skin.Add(i, M);
		SetMaterial(i, D);
	}
}

// ================================================================ Display
ABRCharacterDisplay::ABRCharacterDisplay()
{
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetRelativeRotation(FRotator(0, -90.f, 0));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Head = CreateDefaultSubobject<UBRHeadComponent>(TEXT("Head"));
	Head->SetupAttachment(Body);
	UCapsuleComponent* C = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	C->SetupAttachment(RootComponent);
	C->InitCapsuleSize(24.f, 80.f);
	C->SetRelativeLocation(FVector(0, 0, 80.f));
	C->SetCollisionProfileName(TEXT("BlockAll"));
	C->SetCanEverAffectNavigation(false);
}

void ABRCharacterDisplay::BeginPlay()
{
	BaseYaw = GetActorRotation().Yaw;
	if (Anim) { Body->PlayAnimation(Anim, true); Body->SetPosition(FMath::FRandRange(0.f, Anim->GetPlayLength()), false); }
	if (bCanTurn) Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("TurnAround", "Turn around"));
	Super::BeginPlay();
}

void ABRCharacterDisplay::ApplyState(bool bInstant) { if (bInstant) { Yaw = State * 90.f; SetActorRotation(FRotator(0, BaseYaw + Yaw, 0)); } else SetActorTickEnabled(true); }

void ABRCharacterDisplay::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Left = FMath::FindDeltaAngleDegrees(Yaw, State * 90.f);
	Yaw += FMath::Clamp(Left, -120.f * DeltaSeconds, 120.f * DeltaSeconds);
	SetActorRotation(FRotator(0, BaseYaw + Yaw, 0));
	if (FMath::Abs(Left) < 0.05f) SetActorTickEnabled(false);
}

// ================================================================ Footsteps
UBRFootstepComponent::UBRFootstepComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork; // the pose of this frame is already final: the sound is not one frame late
}

bool UBRFootstepComponent::FootHeight(const USkeletalMeshComponent* M, int32 Side, float& Height, FVector& World)
{
	const USkeletalMesh* Mesh = M ? M->GetSkeletalMeshAsset() : nullptr;
	if (!Mesh) return false;
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	if (Cached.Get() != Mesh)
	{
		Cached = const_cast<USkeletalMesh*>(Mesh);
		TArray<FTransform> C = Ref.GetRefBonePose();
		for (int32 i = 1; i < C.Num(); ++i) C[i] = C[i] * C[Ref.GetParentIndex(i)];
		for (int32 s = 0; s < 2; ++s)
		{
			FFoot& F = Feet[s];
			F.Ankle = Ref.FindBoneIndex(s ? TEXT("foot_r") : TEXT("foot_l")); F.Ball = Ref.FindBoneIndex(s ? TEXT("ball_r") : TEXT("ball_l")); F.bDown = true;
			if (F.Ankle < 0 || F.Ball < 0) continue;
			// soles in the bind pose: below the ankle, a bit behind it, and below the ball
			const FVector A = C[F.Ankle].GetLocation(), B = C[F.Ball].GetLocation(), Back = (A - B).GetSafeNormal2D();
			F.Heel = C[F.Ankle].InverseTransformPosition(FVector(A.X, A.Y, 0) + Back * 3.f); F.Toe = C[F.Ball].InverseTransformPosition(FVector(B.X, B.Y, 0));
		}
	}
	const FFoot& F = Feet[Side];
	const TArray<FTransform>& P = M->GetComponentSpaceTransforms();
	if (!P.IsValidIndex(F.Ankle) || !P.IsValidIndex(F.Ball)) return false;
	const FVector H = P[F.Ankle].TransformPosition(F.Heel), T = P[F.Ball].TransformPosition(F.Toe), Low = H.Z < T.Z ? H : T;
	Height = Low.Z;
	World = M->GetComponentTransform().TransformPosition(Low);
	return true;
}

void UBRFootstepComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(DeltaTime, TickType, Fn);
	const ACharacter* C = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* M = C ? C->GetCharacterMovement() : nullptr;
	if (!M) return;
	const bool bFalling = M->IsFalling();
	const bool bLanded = bWasFalling && M->IsMovingOnGround();
	bWasFalling = bFalling;
	Since += DeltaTime;
	const float Speed = C->GetVelocity().Size2D();
	const FVector Base = C->GetActorLocation() - FVector(0, 0, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (!M->IsMovingOnGround()) { for (FFoot& F : Feet) { F.bDown = false; F.Swing = 1.f; } return; }
	if (bLanded) { LastHeight = 0.f; for (FFoot& F : Feet) { F.bDown = true; F.Swing = 0.f; } LastSide = -1; Step(C, Base, Speed, true); return; }

	const float Run = FMath::Clamp((Speed - 170.f) / 200.f, 0.f, 1.f), Stride = FMath::Lerp(WalkStride, RunStride, Run);
	const bool bMoving = Speed > 25.f;
	const float Expected = Stride / FMath::Max(Speed, 110.f); // seconds between two steps at this speed
	const float Gap = FMath::Clamp(0.55f * Expected, 0.15f, 0.4f);
	bool bBones = false, bSame = true;
	for (int32 s = 0; s < 2; ++s)
	{
		float H; FVector W;
		if (!FootHeight(C->GetMesh(), s, H, W)) continue;
		bBones = true;
		FFoot& F = Feet[s];
		const float Last = F.Last;
		F.Last = H;
		// the ankle against the world: it flies forward and then stops. Works on stairs, where the heights do not
		const FVector Ankle = C->GetMesh()->GetComponentTransform().TransformPosition(C->GetMesh()->GetComponentSpaceTransforms()[F.Ankle].GetLocation());
		const float AnkleSpeed = DeltaTime > KINDA_SMALL_NUMBER ? FVector::Dist2D(Ankle, F.Ankle0) / DeltaTime : 0.f;
		F.Ankle0 = Ankle;
		bSame &= FMath::Abs(H - Last) < 0.001f;
		const float Ref = FMath::Max(Speed, 60.f);
		const bool bFast = AnkleSpeed > Ref * 1.25f && Speed > 12.f;
		if (F.bDown)
		{
			// flying only after a real swing: faster than the body for more than an instant
			F.Swing = bFast ? F.Swing + DeltaTime : 0.f;
			if (F.Swing > 0.045f) F.bDown = false;
			continue;
		}
		F.Swing += DeltaTime;
		// Contact = the moment the foot stops against the ground. Not the lowest point: when walking, the heel skims the floor for 0.14 s before it is planted
		if (F.Swing < 0.09f || AnkleSpeed > Ref * 0.5f || H > Last + 0.4f) continue;
		F.bDown = true; F.Swing = 0.f;
		// one contact = one step, and the feet take turns. Anything else (change of direction, blends) is not a step
		// after a quick change of direction the foot that was heard last does not sound again right away, even if the other one was skipped in between
		const bool bTurned = FVector2D::DotProduct(HeardDir, FVector2D(C->GetVelocity()).GetSafeNormal()) < 0.5;
		if (!bMoving || Since < Gap || (LastSide == s && Since < 1.6f * Expected) || (HeardSide == s && Since < (bTurned ? 0.66f : 0.55f))) { ++Ignored; if (Since < Gap) LastSide = s; continue; } // both feet at once: one sound, and the next one belongs to the other foot
		LastHeight = H; LastSide = s;
		Step(C, W, Speed, false);
	}
	// characters without these bones, or whose pose is not being updated (out of sight): by distance
	Frozen = bBones && bSame && bMoving ? Frozen + DeltaTime : 0.f;
	if (bBones && Frozen < 0.35f) { Travelled = Stride * 0.5f; return; }
	if (!bMoving) { Travelled = Stride * 0.6f; return; }
	Travelled += Speed * DeltaTime;
	if (Travelled >= Stride) { Travelled = 0.f; LastSide = -1; Step(C, Base, Speed, false); }
}

void UBRFootstepComponent::Step(const ACharacter* C, FVector Foot, float Speed, bool bLanded)
{
	Since = 0.f; Travelled = 0.f; ++Steps;
	HeardSide = LastSide; HeardDir = FVector2D(C->GetVelocity()).GetSafeNormal();
	if (History.Num() > 400) History.RemoveAt(0, 200);
	History.Add(FVector(GetWorld()->GetTimeSeconds(), LastSide, LastHeight));
	const float Run = FMath::Clamp((Speed - 170.f) / 200.f, 0.f, 1.f);
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRStep), true, C);
	Q.bReturnFaceIndex = true;
	FName Surface = DefaultSurface;
	LastSurface = NAME_None;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Foot + FVector(0, 0, 28), Foot - FVector(0, 0, 35), ECC_Visibility, Q) && Hit.GetComponent())
	{
		int32 Section = 0;
		const UMaterialInterface* Mat = Hit.FaceIndex >= 0 ? Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section) : nullptr;
		if (!Mat) Mat = Hit.GetComponent()->GetMaterial(0);
		const FString Name = (Mat ? Mat->GetName() : FString()) + TEXT(" ") + Hit.GetComponent()->GetName();
		for (const TPair<FName, FName>& S : Materials) if (Name.Contains(S.Key.ToString())) { Surface = LastSurface = S.Value; break; }
	}
	float V = Volume * FMath::Lerp(0.7f, 1.15f, Run) * (bLanded ? 1.25f : 1.f) * (C->bIsCrouched ? CrouchVolume : 1.f);
	if (const float* K = SurfaceVolume.Find(Surface)) V *= *K;
	const TObjectPtr<USoundBase>* Found = bBarefoot ? BarefootSounds.Find(Surface) : nullptr;
	if (bBarefoot) V *= Found ? BarefootVolume : 0.5f;
	if (!Found) Found = Shoes.Find(Surface);
	if (Found && *Found) UGameplayStatics::PlaySoundAtLocation(this, *Found, Foot, FRotator::ZeroRotator, V, 1.f, 0.f, Attenuation, nullptr, C);
	// clothes brushing: off by default (ClothVolume 0). Together with the steps it sounded like something being dragged
	if (ClothSound && ClothVolume > 0.f && FMath::FRand() < FMath::Lerp(0.1f, 0.35f, Run)) UGameplayStatics::PlaySoundAtLocation(this, ClothSound, C->GetActorLocation(), FRotator::ZeroRotator, ClothVolume, 1.f, 0.f, Attenuation, nullptr, C);
}

// ================================================================ Time capsule
ABRTimeCapsule::ABRTimeCapsule()
{
	const auto Make = [this](const TCHAR* Name, USceneComponent* Parent)
	{
		UStaticMeshComponent* M = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		M->SetupAttachment(Parent);
		M->SetCanEverAffectNavigation(false);
		M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		return M;
	};
	Tin = CreateDefaultSubobject<USceneComponent>(TEXT("Tin"));
	Tin->SetupAttachment(RootComponent);
	Box = Make(TEXT("Box"), Tin);
	Lid = Make(TEXT("Lid"), Tin);
	Mound = Make(TEXT("Mound"), RootComponent);
	Hole = Make(TEXT("Hole"), RootComponent);
	LidOpen = FTransform(FRotator(0, 0, -72.f), FVector(0, -15.f, 6.f));
	Interactable->MaxDistance = 210.f;
}

void ABRTimeCapsule::OnConstruction(const FTransform& T) { Super::OnConstruction(T); Hole->SetVisibility(false); Place(); }

void ABRTimeCapsule::BeginPlay()
{
	// the things are placed in the editor around the box as it is once dug out
	const FTransform OutWorld = OutTransform * GetActorTransform();
	for (AActor* A : Contents) if (A)
	{
		const FTransform Inside = A->GetActorTransform().GetRelativeTransform(OutWorld);
		A->AttachToComponent(Tin, FAttachmentTransformRules::KeepWorldTransform);
		A->SetActorRelativeTransform(Inside);
	}
	if (UBRNarrativeSubsystem* N = Story()) N->OnEvent.AddDynamic(this, &ABRTimeCapsule::HandleEvent);
	Super::BeginPlay();
}

void ABRTimeCapsule::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBRNarrativeSubsystem* N = Story()) N->OnEvent.RemoveAll(this);
	Super::EndPlay(Reason);
}

void ABRTimeCapsule::Use(EBRInputSlot Slot, APawn* Pawn)
{
	const EBRCapsuleState S = GetCapsuleState();
	if (S == EBRCapsuleState::Buried) { Play(DigSound, GetActorLocation()); SetState(int32(EBRCapsuleState::Closed)); }
	// the lid and the things inside are only touched in the inspection
	else if (S == EBRCapsuleState::Closed || S == EBRCapsuleState::Open) if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) P->BeginCapsule(this);
}

void ABRTimeCapsule::SetLid(bool bOpen)
{
	if (GetCapsuleState() != (bOpen ? EBRCapsuleState::Closed : EBRCapsuleState::Open)) return;
	Play(bOpen ? LidSound : CloseSound ? CloseSound : LidSound, Tin->GetComponentLocation());
	SetState(int32(bOpen ? EBRCapsuleState::Open : EBRCapsuleState::Closed));
}

void ABRTimeCapsule::SetHeld(bool b) { bHeld = b; ApplyState(true); }

void ABRTimeCapsule::HandleEvent(FName Name)
{
	// one destination only: nothing happens before it is out or after it was decided
	if (State != int32(EBRCapsuleState::Closed) && State != int32(EBRCapsuleState::Open)) return;
	const int32 D = Name == KeepEvent ? 1 : Name == OfferEvent ? 2 : Name == ReburyEvent ? 3 : 0;
	if (!D) return;
	if (D == 3) Play(DigSound, GetActorLocation());
	SetState(int32(EBRCapsuleState::Open) + D);
	if (UBRNarrativeSubsystem* N = Story()) N->SetFlag(DestinationFlag, D);
}

void ABRTimeCapsule::ApplyState(bool bInstant)
{
	const EBRCapsuleState S = GetCapsuleState();
	const bool bGone = S == EBRCapsuleState::Kept || S == EBRCapsuleState::Offered;
	const bool bInGround = S == EBRCapsuleState::Buried || S == EBRCapsuleState::Reburied;
	Interactable->ClearOption(EBRInputSlot::Primary);
	Interactable->ClearOption(EBRInputSlot::Secondary);
	if (S == EBRCapsuleState::Buried) Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("Dig", "Dig it out"));
	if (S == EBRCapsuleState::Closed || S == EBRCapsuleState::Open) Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("ExamineTin", "Examine the tin"));
	Tin->SetVisibility(!bGone && !bHeld, true);
	Box->SetCollisionEnabled(bGone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Lid->SetCollisionEnabled(bGone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	Mound->SetVisibility(bInGround);
	Hole->SetVisibility(!bInGround);
	for (AActor* A : Contents) if (A)
	{
		if (ABRInspectable* I = Cast<ABRInspectable>(A))
		{
			I->Interactable->bEnabled = false; // chosen in the inspection, never directly
			I->SetAvailable(S == EBRCapsuleState::Open && !bHeld);
			I->SetActorEnableCollision(false);
			continue;
		}
		A->SetActorHiddenInGame(S != EBRCapsuleState::Open);
		A->SetActorEnableCollision(S == EBRCapsuleState::Open);
	}
	if (bInstant) { Out = bInGround ? 0.f : 1.f; LidAlpha = S == EBRCapsuleState::Open ? 1.f : 0.f; Place(); }
	else SetActorTickEnabled(true);
}

void ABRTimeCapsule::Place()
{
	const float A = FMath::SmoothStep(0.f, 1.f, Out), L = FMath::SmoothStep(0.f, 1.f, LidAlpha);
	FTransform T; T.Blend(BuriedTransform, OutTransform, A);
	T.AddToTranslation(FVector(0, 0, FMath::Sin(A * PI) * 14.f)); // lifted, not dragged
	Tin->SetRelativeTransform(T);
	FTransform K; K.Blend(LidClosed, LidOpen, L);
	K.AddToTranslation(FVector(0, 0, FMath::Sin(L * PI) * 9.f));
	Lid->SetRelativeTransform(K);
}

void ABRTimeCapsule::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const EBRCapsuleState S = GetCapsuleState();
	const float TargetOut = S == EBRCapsuleState::Buried || S == EBRCapsuleState::Reburied ? 0.f : 1.f, TargetLid = S == EBRCapsuleState::Open ? 1.f : 0.f;
	Out = FMath::FInterpConstantTo(Out, TargetOut, DeltaSeconds, 0.9f);
	LidAlpha = FMath::FInterpConstantTo(LidAlpha, TargetLid, DeltaSeconds, 1.5f);
	Place();
	if (Out == TargetOut && LidAlpha == TargetLid) SetActorTickEnabled(false);
}

// ================================================================ Ball
ABRBall::ABRBall()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // pushed by Touch, never lifts or blocks the player
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetAngularDamping(0.9f);
	Mesh->SetLinearDamping(0.35f);
	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	Touch->SetupAttachment(Mesh);
	Touch->InitSphereRadius(16.f);
	Touch->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Touch->SetCollisionResponseToAllChannels(ECR_Ignore);
	Touch->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Touch->SetCanEverAffectNavigation(false);
}

void ABRBall::BeginPlay()
{
	Home = Mesh->GetComponentTransform();
	Mesh->SetSimulatePhysics(true);
	Mesh->SetNotifyRigidBodyCollision(true);
	Mesh->OnComponentHit.AddUniqueDynamic(this, &ABRBall::Bounced);
	Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("Kick", "Kick"));
	Super::BeginPlay();
	SetActorTickEnabled(true);
}

void ABRBall::ApplyState(bool bInstant)
{
	if (!bInstant || !HasActorBegunPlay()) return;
	Mesh->SetWorldTransform(Home, false, nullptr, ETeleportType::ResetPhysics);
	Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
}

void ABRBall::Hit(const FVector& V)
{
	Mesh->WakeAllRigidBodies();
	Mesh->SetPhysicsLinearVelocity(V);
	const float R = FMath::Max(Mesh->Bounds.BoxExtent.Z, 1.f);
	Mesh->SetPhysicsAngularVelocityInRadians(FVector(-V.Y, V.X, 0) / R);
	Cooldown = 0.25f;
}

void ABRBall::Bounced(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, FVector Impulse, const FHitResult& Result)
{
	const float Speed = Impulse.Size() / FMath::Max(Mesh->GetMass(), 0.01f), Now = GetWorld()->GetTimeSeconds();
	if (Speed < 60.f || Now - LastBounce < 0.12f) return;
	LastBounce = Now;
	Play(BounceSound, Result.ImpactPoint, FMath::GetMappedRangeValueClamped(FVector2f(60.f, 500.f), FVector2f(0.12f, 0.8f), Speed));
}

void ABRBall::Use(EBRInputSlot Slot, APawn* Pawn)
{
	if (!Pawn) return;
	const FVector D = (Mesh->GetComponentLocation() - Pawn->GetActorLocation()).GetSafeNormal2D();
	Hit(D * KickSpeed + FVector(0, 0, KickSpeed * 0.28f));
	Play(KickSound, Mesh->GetComponentLocation());
	if (UBRNarrativeSubsystem* N = Story()) N->RaiseEvent(KickedEvent);
}

void ABRBall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Cooldown -= DeltaSeconds;
	if (Cooldown > 0.f) return;
	TArray<AActor*> Pawns;
	Touch->GetOverlappingActors(Pawns, APawn::StaticClass());
	for (const AActor* P : Pawns)
	{
		const FVector V = P->GetVelocity() * FVector(1, 1, 0);
		const FVector D = (Mesh->GetComponentLocation() - P->GetActorLocation()).GetSafeNormal2D();
		if ((V | D) < 20.f) continue;
		const FVector Dir = (V.GetSafeNormal() * 0.6f + D * 0.4f).GetSafeNormal();
		Hit(Dir * (V.Size() * 1.15f + PushSpeed));
		Play(KickSound, Mesh->GetComponentLocation(), 0.45f);
		break;
	}
}

// ================================================================ Editor tools
bool UBRCharacterTools::PrepareSkeleton(USkeleton* Skeleton, USkeleton* Source, FName Pelvis)
{
#if WITH_EDITOR
	if (!Skeleton) return false;
	const FReferenceSkeleton& R = Skeleton->GetReferenceSkeleton();
	const int32 P = R.FindBoneIndex(Pelvis);
	if (P == INDEX_NONE) return false;
	Skeleton->Modify();
	for (int32 i = 0; i < R.GetNum(); ++i)
	{
		const bool bAbove = i == 0 || R.BoneIsChildOf(P, i);
		Skeleton->SetBoneTranslationRetargetingMode(i, bAbove ? EBoneTranslationRetargetingMode::Animation : i == P ? EBoneTranslationRetargetingMode::AnimationScaled : EBoneTranslationRetargetingMode::Skeleton);
	}
	if (Source && Source != Skeleton) Skeleton->AddCompatibleSkeleton(Source);
	Skeleton->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}

bool UBRCharacterTools::BuildCue(USoundCue* Cue, const TArray<USoundWave*>& Waves, float Volume, float PitchChange, float VolumeChange)
{
#if WITH_EDITOR
	if (!Cue || Waves.Num() == 0) return false;
	Cue->Modify();
	Cue->FirstNode = nullptr;
	Cue->ResetGraph();
	USoundNodeModulator* Mod = Cue->ConstructSoundNode<USoundNodeModulator>();
	Mod->PitchMin = 1.f - PitchChange; Mod->PitchMax = 1.f + PitchChange; Mod->VolumeMin = 1.f - VolumeChange; Mod->VolumeMax = 1.f;
	USoundNode* Source = nullptr;
	USoundNodeRandom* Random = nullptr;
	if (Waves.Num() > 1) { Random = Cue->ConstructSoundNode<USoundNodeRandom>(); Random->bRandomizeWithoutReplacement = true; Source = Random; }
	for (int32 i = 0; i < Waves.Num(); ++i)
	{
		USoundNodeWavePlayer* P = Cue->ConstructSoundNode<USoundNodeWavePlayer>();
		P->SetSoundWave(Waves[i]);
		if (!Random) { Source = P; break; }
		while (Random->ChildNodes.Num() <= i) Random->InsertChildNode(Random->ChildNodes.Num());
		Random->ChildNodes[i] = P; Random->Weights[i] = 1.f;
	}
	if (Mod->ChildNodes.Num() == 0) Mod->InsertChildNode(0);
	Mod->ChildNodes[0] = Source;
	Cue->FirstNode = Mod;
	Cue->VolumeMultiplier = Volume;
	Cue->LinkGraphNodesFromSoundNodes();
	Cue->PostEditChange();
	Cue->MarkPackageDirty();
	return Cue->IsPlayable();
#else
	return false;
#endif
}

int32 UBRCharacterTools::SetScreenSizes(USkeletalMesh* Mesh, const TArray<float>& Sizes)
{
	int32 N = 0;
#if WITH_EDITOR
	if (!Mesh) return 0;
	Mesh->Modify();
	for (int32 i = 0; i < Mesh->GetLODNum() && i < Sizes.Num(); ++i) if (FSkeletalMeshLODInfo* L = Mesh->GetLODInfo(i)) { L->ScreenSize.Default = Sizes[i]; ++N; }
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
#endif
	return N;
}

#undef LOCTEXT_NAMESPACE
