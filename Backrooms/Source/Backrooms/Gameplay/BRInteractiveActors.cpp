#include "BRInteractiveActors.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/LightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "Backrooms"

namespace BRMesh
{
	/** Only the interaction ray touches these meshes; bodies are blocked by simple volumes */
	static void RayOnly(UPrimitiveComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SetCollisionObjectType(ECC_WorldDynamic);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		C->SetCanEverAffectNavigation(false);
	}
	static void Clear(TArray<TObjectPtr<UStaticMeshComponent>>& Meshes)
	{
		for (UStaticMeshComponent* M : Meshes) if (M) M->DestroyComponent();
		Meshes.Reset();
	}
	static UStaticMeshComponent* Add(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, const FTransform& T)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		C->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		C->SetupAttachment(Parent);
		C->SetRelativeTransform(T);
		RayOnly(C);
		C->RegisterComponent();
		return C;
	}
}

// ================================================================ Mover
ABRMover::ABRMover()
{
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(RootComponent);
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(RootComponent);
	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Pivot);
	BRMesh::RayOnly(Leaf);
	LeafExtra = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeafExtra"));
	LeafExtra->SetupAttachment(Leaf);
	BRMesh::RayOnly(LeafExtra);
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Pivot);
	Blocker->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Blocker->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Blocker->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Blocker->SetCanEverAffectNavigation(false);
	PeepholeTarget = CreateDefaultSubobject<USphereComponent>(TEXT("PeepholeTarget"));
	PeepholeTarget->SetupAttachment(Pivot);
	PeepholeTarget->InitSphereRadius(17.f); // from a comfortable distance, without having to aim at the lens itself
	BRMesh::RayOnly(PeepholeTarget);
	PeepholeCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PeepholeCamera"));
	PeepholeCamera->SetupAttachment(Pivot);
	PeepholeCamera->FieldOfView = 125.f;
	PeepholeInteractable = CreateDefaultSubobject<UBRInteractableComponent>(TEXT("PeepholeInteractable"));
	PeepholeInteractable->MaxDistance = 230.f;
	LockedHint = LOCTEXT("Locked", "It's locked.");
}

void ABRMover::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	if (const UStaticMesh* M = Leaf->GetStaticMesh())
	{
		const FBox B = M->GetBoundingBox().TransformBy(Leaf->GetRelativeTransform());
		Blocker->SetBoxExtent(B.GetExtent().ComponentMax(FVector(1.f)));
		Blocker->SetRelativeLocation(B.GetCenter());
	}
	// glass has no collision of its own: with a second mesh the whole volume answers to the crosshair
	Blocker->SetCollisionResponseToChannel(ECC_Visibility, LeafExtra->GetStaticMesh() ? ECR_Block : ECR_Ignore);
	PeepholeTarget->SetRelativeLocation(PeepholeOffset - PeepholeOutside.GetSafeNormal() * 16.f); // only on the inner side: outside, the door still answers
	PeepholeTarget->SetCollisionEnabled(bPeephole ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	PeepholeCamera->SetRelativeLocationAndRotation(PeepholeOffset + PeepholeOutside * 9.f, PeepholeOutside.Rotation());
	Pivot->SetRelativeTransform(PivotAt(bStartOpen ? 1.f : 0.f));
}

void ABRMover::BeginPlay()
{
	PeepholeInteractable->TargetComponent = PeepholeTarget;
	PeepholeInteractable->bEnabled = bPeephole;
	PeepholeInteractable->SetOption(EBRInputSlot::Primary, LOCTEXT("Peep", "Look through peephole"));
	PeepholeInteractable->OnInteract.AddDynamic(this, &ABRMover::HandlePeephole);
	for (AActor* A : Contents) if (A) A->AttachToComponent(Pivot, FAttachmentTransformRules::KeepWorldTransform);
	if (UBRNarrativeSubsystem* N = Story()) N->OnFlagChanged.AddUniqueDynamic(this, &ABRMover::HandleFlag); // shows "Unlock" as soon as the key is owned
	Super::BeginPlay();
}

float ABRMover::Eased(float A) const
{
	const float Soft = FMath::SmoothStep(0.f, 1.f, A);
	if (!bClosing) return Soft;
	// closing: 1 -> 0. Starts gently and still has speed when it touches the frame
	const float P = 1.f - A;
	return 1.f - FMath::Lerp(1.f - Soft, FMath::Pow(P, 1.7f), CloseSnap);
}

FVector ABRMover::SoundPoint() const { return Blocker->GetComponentLocation(); }

void ABRMover::PlayMove(USoundBase* Sound)
{
	if (Moving) { Moving->FadeOut(0.08f, 0.f); Moving = nullptr; }
	if (Sound) Moving = UGameplayStatics::SpawnSoundAttached(Sound, Blocker, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, MoveVolume, FMath::FRandRange(0.96f, 1.04f), 0.f, Attenuation);
}

FTransform ABRMover::PivotAt(float E) const
{
	return MoveType == EBRMoveType::Rotate ? FTransform(FRotator(0, OpenAngle * E, 0), HingeOffset) : FTransform(HingeOffset + SlideOffset * E);
}

bool ABRMover::Crosses(const ABRMover* Other, float A) const
{
	const auto Box = [](const ABRMover* M, float At, FVector& Centre, FVector (&Axis)[3], FVector& Ext)
	{
		const FTransform T = M->Blocker->GetRelativeTransform() * M->PivotAt(At) * M->GetActorTransform();
		Centre = T.GetLocation();
		for (int32 i = 0; i < 3; ++i) Axis[i] = T.GetUnitAxis(static_cast<EAxis::Type>(i + 1));
		Ext = (M->Blocker->GetUnscaledBoxExtent() * M->GetActorScale3D().GetAbs() - FVector(0.8f)).ComponentMax(FVector(0.1f));
	};
	FVector C0, C1, E0, E1, X0[3], X1[3];
	Box(this, A, C0, X0, E0); Box(Other, Other->Eased(Other->Alpha), C1, X1, E1);
	// separating axes of two boxes
	TArray<FVector, TInlineAllocator<15>> Axes;
	for (int32 i = 0; i < 3; ++i) { Axes.Add(X0[i]); Axes.Add(X1[i]); for (int32 j = 0; j < 3; ++j) Axes.Add(FVector::CrossProduct(X0[i], X1[j])); }
	for (const FVector& N : Axes)
	{
		if (N.SizeSquared() < 1e-4) continue;
		double R = 0;
		for (int32 i = 0; i < 3; ++i) R += E0[i] * FMath::Abs(X0[i] | N) + E1[i] * FMath::Abs(X1[i] | N);
		if (FMath::Abs((C1 - C0) | N) > R) return false;
	}
	return true;
}

bool ABRMover::WouldHit(float A) const
{
	const FTransform T = Blocker->GetRelativeTransform() * PivotAt(A) * GetActorTransform();
	const FVector Ext = Blocker->GetUnscaledBoxExtent() * GetActorScale3D().GetAbs();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRMover), false, this);
	for (AActor* C : Contents) if (C) Q.AddIgnoredActor(C);
	TArray<FOverlapResult> Hits;
	// people: stop as soon as the leaf touches them
	GetWorld()->OverlapMultiByObjectType(Hits, T.GetLocation(), T.GetRotation(), FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox((Ext - FVector(0.5f)).ComponentMax(FVector(0.5f))), Q);
	if (Hits.Num() > 0) { BlockedBy = Hits[0].GetComponent(); return true; }
	// things: smaller box, so that hinges and frames do not count; the handle (thickness) does not count either
	FVector Small = (Ext - FVector(3.f)).ComponentMax(FVector(0.5f)), Shift = FVector::ZeroVector;
	if (MoveType == EBRMoveType::Rotate)
	{
		// the strip next to the hinge never travels: leave it out, or the wall beside the door would stop it
		const int32 Wide = Ext.X < Ext.Y ? 1 : 0;
		const float Skip = FMath::Min(8.f, Ext[Wide] * 0.3f);
		Small[1 - Wide] = Ext[1 - Wide] * 0.25f;
		Small[Wide] = FMath::Max(Ext[Wide] - Skip, 0.5f);
		Shift[Wide] = FMath::Sign((Blocker->GetRelativeLocation() - HingeOffset)[Wide]) * (Skip - 3.f);
	}
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic); Objects.AddObjectTypesToQuery(ECC_WorldDynamic); Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	GetWorld()->OverlapMultiByObjectType(Hits, T.GetLocation() + T.GetRotation().RotateVector(Shift), T.GetRotation(), Objects, FCollisionShape::MakeBox(Small), Q);
	for (const FOverlapResult& H : Hits)
	{
		UPrimitiveComponent* C = H.GetComponent();
		if (C && C->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && !IgnoredWhileMoving.Contains(C)) { BlockedBy = C; return true; }
	}
	// other doors and drawers: never one through the other. If they already touch, going away is allowed
	Hits.Reset();
	GetWorld()->OverlapMultiByObjectType(Hits, T.GetLocation(), T.GetRotation(), Objects, FCollisionShape::MakeBox(Ext), Q);
	for (const FOverlapResult& H : Hits)
	{
		const ABRMover* M = Cast<ABRMover>(H.GetActor());
		if (M && M != this && !Contents.Contains(M) && !M->Contents.Contains(this) && Crosses(M, A) && !Crosses(M, Eased(Alpha))) { BlockedBy = H.GetComponent(); return true; }
	}
	return false;
}

void ABRMover::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// the handle goes down before the leaf moves
	if (Wait > 0.f) { Wait -= DeltaSeconds; return; }
	if (!bStarted)
	{
		bStarted = true;
		if (IsOpen()) Play(OpenSound, SoundPoint());
		PlayMove(IsOpen() ? MoveSound : CloseMoveSound);
	}
	const float Target = IsOpen() ? 1.f : 0.f;
	const float Next = FMath::FInterpConstantTo(Alpha, Target, DeltaSeconds, 1.f / FMath::Max(Duration, 0.05f));
	bBlocked = WouldHit(Eased(Next));
	if (bBlocked) { if (Moving) { Moving->FadeOut(0.1f, 0.f); Moving = nullptr; } return; } // waits and goes on when the way is free
	Alpha = Next;
	Pivot->SetRelativeTransform(PivotAt(Eased(Alpha)));
	if (FMath::IsNearlyEqual(Alpha, Target))
	{
		SetActorTickEnabled(false);
		if (Moving) { Moving->FadeOut(0.12f, 0.f); Moving = nullptr; }
		Play(IsOpen() ? OpenEndSound : CloseSound, SoundPoint()); // exactly at the contact
	}
}

void ABRMover::Refresh()
{
	if (IsLocked()) Interactable->SetOption(EBRInputSlot::Primary, Story() && Story()->HasItem(KeyItem) ? LOCTEXT("Unlock", "Unlock") : LOCTEXT("Open", "Open"));
	else Interactable->SetOption(EBRInputSlot::Primary, IsOpen() ? LOCTEXT("Close", "Close") : LOCTEXT("Open", "Open"));
	if (bCanKnock && !IsOpen()) Interactable->SetOption(EBRInputSlot::Secondary, LOCTEXT("Knock", "Knock"));
	else if (bCanKnock) Interactable->ClearOption(EBRInputSlot::Secondary);
	PeepholeInteractable->bEnabled = bPeephole && !IsOpen();
}

void ABRMover::ApplyState(bool bInstant)
{
	const float Target = IsOpen() ? 1.f : 0.f;
	Refresh();
	if (bInstant)
	{
		Alpha = Target; bBlocked = false; KnocksLeft = 0;
		Wait = 0.f; bClosing = !IsOpen();
		if (Moving) { Moving->Stop(); Moving = nullptr; }
		Pivot->SetRelativeTransform(PivotAt(Alpha));
		SetActorTickEnabled(false);
	}
	else if (!FMath::IsNearlyEqual(Alpha, Target))
	{
		// whatever already touches the leaf (floor, cabinet, wall) never blocks it
		IgnoredWhileMoving.Reset();
		const FTransform T = Blocker->GetComponentTransform();
		FCollisionObjectQueryParams Objects;
		Objects.AddObjectTypesToQuery(ECC_WorldStatic); Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		TArray<FOverlapResult> Hits;
		GetWorld()->OverlapMultiByObjectType(Hits, T.GetLocation(), T.GetRotation(), Objects,
			FCollisionShape::MakeBox(Blocker->GetScaledBoxExtent()), FCollisionQueryParams(SCENE_QUERY_STAT(BRMoverStart), false, this));
		for (const FOverlapResult& H : Hits) if (H.GetComponent()) IgnoredWhileMoving.Add(H.GetComponent());
		// nor does the piece of furniture it closes against, even when the leaf comes from outside
		Hits.Reset();
		const FTransform Shut = Blocker->GetRelativeTransform() * PivotAt(0.f) * GetActorTransform();
		GetWorld()->OverlapMultiByObjectType(Hits, Shut.GetLocation(), Shut.GetRotation(), FCollisionObjectQueryParams(ECC_WorldStatic),
			FCollisionShape::MakeBox(Blocker->GetScaledBoxExtent()), FCollisionQueryParams(SCENE_QUERY_STAT(BRMoverShut), false, this));
		for (const FOverlapResult& H : Hits) if (H.GetComponent() && H.GetComponent()->Mobility == EComponentMobility::Static) IgnoredWhileMoving.Add(H.GetComponent());
		// changing direction halfway: the other rhythm starts from the same place
		if (bClosing == IsOpen())
		{
			const float Place = Eased(Alpha);
			bClosing = !IsOpen();
			float Lo = 0.f, Hi = 1.f;
			for (int32 i = 0; i < 14; ++i) { const float M = (Lo + Hi) * 0.5f; if (Eased(M) < Place) Lo = M; else Hi = M; }
			Alpha = FMath::Clamp((Lo + Hi) * 0.5f, 0.f, 1.f);
		}
		bStarted = false;
		SetActorTickEnabled(true);
	}
}

void ABRMover::SetOpen(bool bOpen)
{
	if (bOpen == IsOpen()) return;
	const bool bResting = !IsActorTickEnabled();
	SetState(bOpen != bStartOpen ? (State | 1) : (State & ~1));
	if (bResting && (bOpen || MoveType == EBRMoveType::Slide)) { Play(HandleSound, SoundPoint()); Wait = bOpen ? HandleDelay : 0.f; }
	if (bOpen) if (UBRNarrativeSubsystem* N = Story()) N->RaiseEvent(OpenedEvent);
}

void ABRMover::Use(EBRInputSlot Slot, APawn* Pawn)
{
	if (Slot == EBRInputSlot::Secondary)
	{
		if (bCanKnock && KnocksLeft == 0) { Knock(KnockCount); bPlayerKnock = true; }
		return;
	}
	if (IsLocked())
	{
		if (Story() && Story()->HasItem(KeyItem))
		{
			Play(UnlockSound, Leaf->Bounds.Origin);
			Unlock();
			return;
		}
		Play(LockedSound, Leaf->Bounds.Origin);
		Hint(this, LockedHint);
		if (UBRNarrativeSubsystem* N = Story()) N->RaiseEvent(LockedEvent);
		return;
	}
	SetOpen(!IsOpen());
}

void ABRMover::Knock(int32 Count)
{
	KnocksLeft = KnocksTotal = Count; bPlayerKnock = false;
	KnockOnce();
}

void ABRMover::KnockOnce()
{
	if (KnocksLeft <= 0) return;
	--KnocksLeft;
	Play(KnockSound, Blocker->GetComponentLocation(), 1.f, FMath::FRandRange(0.95f, 1.05f));
	UE_LOG(LogBRGameplay, Log, TEXT("Knock on %s (%d left)"), *GetName(), KnocksLeft);
	if (KnocksLeft > 0)
	{
		const int32 Done = KnocksTotal - KnocksLeft; // knocks already heard
		const bool bPattern = KnockPattern.Num() == KnocksTotal && KnockPattern.IsValidIndex(Done);
		GetWorldTimerManager().SetTimer(KnockTimer, this, &ABRMover::KnockOnce, bPattern ? FMath::Max(KnockPattern[Done] - KnockPattern[Done - 1], 0.05f) : KnockInterval, false);
	}
	else if (bPlayerKnock) { if (UBRNarrativeSubsystem* N = Story()) N->RaiseEvent(KnockEvent); }
}

void ABRMover::HandlePeephole(EBRInputSlot Slot, APawn* Pawn)
{
	if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) P->BeginPeephole(this);
	if (UBRNarrativeSubsystem* N = Story()) N->RaiseEvent(PeepholeEvent);
}

// ================================================================ Light switch
ABRLightSwitch::ABRLightSwitch()
{
	Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	Plate->SetupAttachment(RootComponent);
	BRMesh::RayOnly(Plate);
	Rocker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rocker"));
	Rocker->SetupAttachment(Plate);
	BRMesh::RayOnly(Rocker);
}

void ABRLightSwitch::SetLightsOn(AActor* Actor, bool bOn)
{
	if (!Actor) return;
	TInlineComponentArray<ULightComponent*> Comps(Actor);
	// Hidden in game, not visibility: BP_EnvironmentLight and the events own the visibility and the intensity.
	// A lamp shines only when both agree, so changing the time of day cannot turn on a lamp the player switched off.
	for (ULightComponent* L : Comps) L->SetHiddenInGame(!bOn);
}

void ABRLightSwitch::Use(EBRInputSlot Slot, APawn* Pawn)
{
	Play(ClickSound, GetActorLocation());
	SetState(State == 1 ? 0 : 1);
}

void ABRLightSwitch::ApplyState(bool bInstant)
{
	for (AActor* L : Lights) SetLightsOn(L, IsOn());
	Rocker->SetRelativeRotation(FRotator(0, 0, IsOn() ? RockerAngle : -RockerAngle));
	Interactable->SetOption(EBRInputSlot::Primary, IsOn() ? LOCTEXT("LightOff", "Turn off") : LOCTEXT("LightOn", "Turn on"));
}

// ================================================================ Prop
ABRProp::ABRProp()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
}

// ================================================================ Inspectable
ABRInspectable::ABRInspectable()
{
	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->SetupAttachment(RootComponent);
	BRMesh::RayOnly(Bounds);
}

TArray<UStaticMeshComponent*> ABRInspectable::BuildParts(AActor* Owner, USceneComponent* Parent, const UBRItemData* Item)
{
	TArray<UStaticMeshComponent*> Out;
	if (Item) for (const FBRItemPart& P : Item->Parts) Out.Add(BRMesh::Add(Owner, Parent, P.Mesh, P.Transform));
	return Out;
}

void ABRInspectable::UpdateParts(const TArray<UStaticMeshComponent*>& Meshes, const UBRItemData* Item, float DeltaSeconds)
{
	if (!Item) return;
	for (int32 i = 0; i < Meshes.Num() && Item->Parts.IsValidIndex(i); ++i)
	{
		UStaticMeshComponent* M = Meshes[i];
		const FBRItemPart& P = Item->Parts[i];
		const UBRNarrativeSubsystem* N = M ? UBRNarrativeSubsystem::Get(M) : nullptr;
		if (!N) continue;
		M->SetVisibility(N->CheckConditions(P.VisibleWhen));
		if (P.AnimFlag.IsNone()) continue;
		const FTransform Target = N->GetFlag(P.AnimFlag) > 0 ? P.AltTransform : P.Transform;
		if (DeltaSeconds <= 0.f) M->SetRelativeTransform(Target);
		else M->SetRelativeLocationAndRotation(FMath::VInterpTo(M->GetRelativeLocation(), Target.GetLocation(), DeltaSeconds, 7.f),
			FMath::QInterpTo(M->GetRelativeRotation().Quaternion(), Target.GetRotation(), DeltaSeconds, 7.f));
	}
}

FBox ABRInspectable::PartsBounds(const UBRItemData* Item)
{
	FBox B(ForceInit);
	if (Item) for (const FBRItemPart& P : Item->Parts) if (P.Mesh) B += P.Mesh->GetBoundingBox().TransformBy(P.Transform);
	return B.IsValid ? B : FBox(FVector(-3.f), FVector(3.f));
}

void ABRInspectable::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	BuildMeshes();
}

// the meshes are not saved in the level, so they are made again when the game starts
void ABRInspectable::BeginPlay() { BuildMeshes(); Super::BeginPlay(); }

void ABRInspectable::BuildMeshes()
{
	BRMesh::Clear(PartMeshes);
	for (UStaticMeshComponent* M : BuildParts(this, RootComponent, Item)) { M->SetCollisionEnabled(ECollisionEnabled::NoCollision); PartMeshes.Add(M); }
	const FBox B = PartsBounds(Item);
	Bounds->SetBoxExtent(B.GetExtent() + FVector(1.f)); // thin objects stay easy to aim at
	Bounds->SetRelativeLocation(B.GetCenter());
}

void ABRInspectable::Use(EBRInputSlot Slot, APawn* Pawn)
{
	if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) P->BeginInspect(Item, this);
}

void ABRInspectable::Take()
{
	if (!Item || State == 1) return;
	SetState(1, true);
	if (UBRNarrativeSubsystem* N = Story()) { N->GiveItem(Item->Id); N->RaiseEvent(Item->RaiseEventOnTake); }
}

void ABRInspectable::SetInspecting(bool bInspecting)
{
	SetActorHiddenInGame(bInspecting || State == 1 || !bAvailable);
	if (!bInspecting) UpdateParts(ObjectPtrDecay(PartMeshes), Item, 0.f);
}

void ABRInspectable::ApplyState(bool bInstant)
{
	Interactable->SetOption(EBRInputSlot::Primary, Item ? FText::Format(LOCTEXT("Inspect", "Inspect {0}"), Item->DisplayName) : LOCTEXT("InspectShort", "Inspect"));
	SetActorPresent(this, State != 1 && bAvailable);
	UpdateParts(ObjectPtrDecay(PartMeshes), Item, 0.f);
}

void ABRInspectable::SetAvailable(bool b)
{
	bAvailable = b;
	SetActorPresent(this, State != 1 && b);
}

// ================================================================ Activity
void ABRActivity::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	BuildMeshes();
}

void ABRActivity::BeginPlay() { BuildMeshes(); Super::BeginPlay(); }

void ABRActivity::BuildMeshes()
{
	BRMesh::Clear(BeforeMeshes); BRMesh::Clear(AfterMeshes);
	for (const FBRPlacedMesh& M : Before) BeforeMeshes.Add(BRMesh::Add(this, RootComponent, M.Mesh, M.Transform));
	for (const FBRPlacedMesh& M : After) { AfterMeshes.Add(BRMesh::Add(this, RootComponent, M.Mesh, M.Transform)); AfterMeshes.Last()->SetVisibility(false); }
}

void ABRActivity::Use(EBRInputSlot Slot, APawn* Pawn)
{
	if (State == 1 || bBusy) return;
	Play(UseSound, GetActorLocation());
	ABRPlayerSystems* P = FadeTime > 0.f ? ABRPlayerSystems::Get(this) : nullptr;
	if (!P) { Finish(); return; }
	bBusy = true;
	P->Fade(true, 0.35f);
	GetWorldTimerManager().SetTimer(FadeTimer, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		bBusy = false;
		Finish();
		if (ABRPlayerSystems* S = ABRPlayerSystems::Get(this)) S->Fade(false, 0.5f);
	}), 0.35f + FadeTime, false);
}

void ABRActivity::Finish()
{
	SetState(1);
	UBRNarrativeSubsystem* N = Story();
	if (!N || ObjectiveId.IsNone()) return;
	const FName Steps(*(TEXT("Steps.") + ObjectiveId.ToString()));
	N->SetFlag(Steps, N->GetFlag(Steps) + 1);
	if (N->GetFlag(Steps) >= StepsNeeded) N->CompleteObjective(ObjectiveId);
}

void ABRActivity::ApplyState(bool bInstant)
{
	const bool bDone = State == 1;
	if (!bDone && bBusy && bInstant) { GetWorldTimerManager().ClearTimer(FadeTimer); bBusy = false; if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) P->Fade(false, 0.f); }
	for (UStaticMeshComponent* M : BeforeMeshes) if (M) { M->SetVisibility(!bDone); M->SetCollisionEnabled(bDone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly); }
	for (UStaticMeshComponent* M : AfterMeshes) if (M) { M->SetVisibility(bDone); M->SetCollisionEnabled(bDone ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision); }
	if (bDone) Interactable->ClearOption(EBRInputSlot::Primary); else Interactable->SetOption(EBRInputSlot::Primary, Verb);
}

#undef LOCTEXT_NAMESPACE
