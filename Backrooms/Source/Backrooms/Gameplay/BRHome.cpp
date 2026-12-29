#include "BRHome.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "Backrooms"

// ================================================================ Chore
ABRChore::ABRChore()
{
	Aim = CreateDefaultSubobject<UBoxComponent>(TEXT("Aim"));
	Aim->SetupAttachment(RootComponent);
	Aim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Aim->SetCollisionObjectType(ECC_WorldDynamic);
	Aim->SetCollisionResponseToAllChannels(ECR_Ignore);
	Aim->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Aim->SetCanEverAffectNavigation(false);
}

void ABRChore::OnConstruction(const FTransform& T) { Super::OnConstruction(T); Build(); Show(); }
void ABRChore::BeginPlay() { Build(); Super::BeginPlay(); }
void ABRChore::EndPlay(const EEndPlayReason::Type Reason) { if (bBusy) End(false); Super::EndPlay(Reason); }

void ABRChore::Build()
{
	for (UStaticMeshComponent* M : Shown) if (M) M->DestroyComponent();
	Shown.Reset();
	FBox B(ForceInit);
	for (const FBRChoreMesh& C : Meshes)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		M->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		M->SetMobility(EComponentMobility::Movable);
		M->SetStaticMesh(C.Mesh);
		M->SetupAttachment(RootComponent);
		M->SetRelativeTransform(C.Transform);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCanEverAffectNavigation(false);
		M->RegisterComponent();
		Shown.Add(M);
		if (C.Mesh) B += C.Mesh->GetBoundingBox().TransformBy(C.Transform);
	}
	if (B.IsValid) { Aim->SetRelativeLocation(B.GetCenter()); Aim->SetBoxExtent(B.GetExtent() + FVector(1.5f)); }
}

void ABRChore::Show()
{
	for (int32 i = 0; i < Shown.Num() && Meshes.IsValidIndex(i); ++i)
	{
		const FBRChoreMesh& C = Meshes[i];
		Shown[i]->SetVisibility(State >= C.FromState && State <= C.ToState && !(bPlaying && C.bTaken && C.ToState == State));
	}
	if (Tool) Tool->SetActorHiddenInGame(bPlaying);
}

void ABRChore::ApplyState(bool bInstant)
{
	if (bInstant && bBusy) End(false);
	Show();
	if (State < Animations.Num()) Interactable->SetOption(EBRInputSlot::Primary, Verb); else Interactable->ClearOption(EBRInputSlot::Primary);
	Aim->SetCollisionEnabled(State < Animations.Num() ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

void ABRChore::Use(EBRInputSlot Slot, APawn* Pawn)
{
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	if (bBusy || !P || !Pawn || !Animations.IsValidIndex(State) || !P->BeginChore(this)) return;
	Player = Pawn; From = Pawn->GetActorTransform();
	bBusy = true; bPlaying = false; Walk = 0.f;
	SetActorTickEnabled(true);
}

void ABRChore::Tick(float Dt)
{
	Super::Tick(Dt);
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	APawn* Pawn = Player.Get();
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!bBusy || !P || !PC) { if (bBusy) End(false); SetActorTickEnabled(false); return; }
	const FTransform Goal = FTransform(FRotator(0, Stand.Rotator().Yaw, 0), Stand.GetLocation()) * FTransform(FRotator(0, GetActorRotation().Yaw, 0), GetActorLocation());
	const float Dist = FVector::Dist2D(From.GetLocation(), Goal.GetLocation());
	if (Walk < 1.f)
	{
		Walk = FMath::Min(1.f, Walk + Dt / FMath::Clamp(Dist / 130.f, 0.35f, 0.9f));
		const float A = FMath::SmoothStep(0.f, 1.f, Walk);
		FVector L = FMath::Lerp(From.GetLocation(), Goal.GetLocation(), A); L.Z = Pawn->GetActorLocation().Z;
		Pawn->SetActorLocation(L, true);
	}
	// the look goes to the work, and follows it
	FVector Point = GetActorTransform().TransformPosition(Animations[State] && Animations[State]->Look.Num() ? Animations[State]->Look[0].Point : FVector::ZeroVector);
	if (bPlaying) P->Hands->GetLook(Point);
	const FVector Eye = UGameplayStatics::GetPlayerCameraManager(this, 0)->GetCameraLocation();
	const FRotator Want = (Point - Eye).Rotation();
	PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), FRotator(Want.Pitch, Want.Yaw, 0), Dt, bPlaying ? 5.f : 6.5f));
	if (Walk >= 1.f && !bPlaying && P->IsCamcorderStowed() && P->IsStanding()) // both hands free first
	{
		bPlaying = true;
		P->Hands->Play(Animations[State], this, Tool, Attenuation);
		Show();
	}
	else if (bPlaying && P->Hands->GetTime() >= Animations[State]->Duration - 0.001f) End(true);
}

void ABRChore::End(bool bDone)
{
	if (!bBusy) return;
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	if (P && bPlaying) bDone |= P->Hands->IsDone(); // already past the point where it counts
	bBusy = bPlaying = false;
	SetActorTickEnabled(false);
	if (P) { P->Hands->Stop(); P->EndChore(this); }
	if (!bDone) { Show(); return; }
	SetState(State + 1);
	UBRNarrativeSubsystem* N = Story();
	if (!N) return;
	if (State >= Animations.Num()) N->RaiseEvent(DoneEvent);
	if (ObjectiveId.IsNone()) return;
	const FName Steps(*(TEXT("Steps.") + ObjectiveId.ToString()));
	N->SetFlag(Steps, N->GetFlag(Steps) + 1);
	if (N->GetFlag(Steps) >= StepsNeeded) N->CompleteObjective(ObjectiveId);
}

// ================================================================ Wardrobe
ABRWardrobe::ABRWardrobe()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Aim = CreateDefaultSubobject<UBoxComponent>(TEXT("Aim"));
	Aim->SetupAttachment(RootComponent);
	Aim->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Aim->SetCollisionObjectType(ECC_WorldDynamic);
	Aim->SetCollisionResponseToAllChannels(ECR_Ignore);
	Aim->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Aim->SetCanEverAffectNavigation(false);
}

void ABRWardrobe::OnConstruction(const FTransform& T)
{
	Super::OnConstruction(T);
	if (!Mesh->GetStaticMesh()) return;
	const FBox B = Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Mesh->GetRelativeTransform()).ExpandBy(FVector(-2.f, AimMargin, -2.f));
	Aim->SetRelativeLocation(B.GetCenter());
	Aim->SetBoxExtent(B.GetExtent());
}

void ABRWardrobe::BeginPlay()
{
	if (UBRNarrativeSubsystem* N = Story()) N->OnFlagChanged.AddUniqueDynamic(this, &ABRWardrobe::HandleFlag);
	Super::BeginPlay();
}

void ABRWardrobe::HandleFlag(FName Flag, int32 Value) { if (Flag == ABRPlayerSystems::ClothesFlag) Refresh(); }

void ABRWardrobe::Refresh()
{
	const ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	const bool bNight = P && P->IsInSleepwear();
	if (bNight) Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("GetDressed", "Get dressed"));
	else if (bBothWays) Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("PutPyjamas", "Put on pyjamas"));
	else Interactable->ClearOption(EBRInputSlot::Primary);
}

void ABRWardrobe::ApplyState(bool bInstant)
{
	if (bInstant && bChanging)
	{
		bChanging = false;
		for (FTimerHandle& T : Timers) GetWorldTimerManager().ClearTimer(T);
		if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) { P->Fade(false, 0.f); P->SetPlayerLocked(false); }
	}
	Refresh();
}

void ABRWardrobe::Use(EBRInputSlot Slot, APawn* Pawn)
{
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	if (!P || bChanging) return;
	bChanging = true;
	const FVector At = Aim->Bounds.Origin;
	P->PutCamcorderAway();
	P->SetPlayerLocked(true);
	P->Fade(true, 0.55f);
	Play(OpenSound, At, 0.8f);
	const auto Later = [this](int32 i, float Time, TFunction<void()> F) { GetWorldTimerManager().SetTimer(Timers[i], FTimerDelegate::CreateWeakLambda(this, MoveTemp(F)), Time, false); };
	Later(0, 0.75f, [this, At] { Play(ClothesSound, At, 0.8f); });
	Later(1, 1.1f, [this] { if (ABRPlayerSystems* S = ABRPlayerSystems::Get(this)) S->SetClothes(S->IsInSleepwear() ? 2 : 1); });
	Later(2, 0.55f + DarkTime - 0.35f, [this, At] { Play(CloseSound, At, 0.8f); });
	Later(3, 0.55f + DarkTime, [this]
	{
		bChanging = false;
		if (ABRPlayerSystems* S = ABRPlayerSystems::Get(this)) { S->Fade(false, 0.8f); S->SetPlayerLocked(false); }
		SetState(1);
	});
}

// ================================================================ Sound zone
ABRSoundZone::ABRSoundZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(false);
	Box->InitBoxExtent(FVector(200.f));
}

void ABRSoundZone::Tick(float Dt)
{
	Super::Tick(Dt);
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	const FVector L = Box->GetComponentTransform().InverseTransformPosition(Cam->GetCameraLocation()), E = Box->GetUnscaledBoxExtent();
	const bool bNow = FMath::Abs(L.X) <= E.X && FMath::Abs(L.Y) <= E.Y && FMath::Abs(L.Z) <= E.Z;
	if (bNow == bInside) return;
	bInside = bNow;
	const FName Tag = GetFName();
	if (bInside)
	{
		if (Reverb) UGameplayStatics::ActivateReverbEffect(this, Reverb, Tag, Priority, ReverbVolume, FadeTime);
		if (Ambience)
		{
			if (!Voice) { Voice = UGameplayStatics::CreateSound2D(this, Ambience, 1.f, 1.f, 0.f, nullptr, false, false); if (Voice) Voice->bIsUISound = false; }
			if (Voice) Voice->FadeIn(FadeTime * 1.5f, AmbienceVolume);
		}
	}
	else
	{
		if (Reverb) UGameplayStatics::DeactivateReverbEffect(this, Tag);
		if (Voice) Voice->FadeOut(FadeTime * 1.5f, 0.f);
	}
}

void ABRSoundZone::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bInside && Reverb) UGameplayStatics::DeactivateReverbEffect(this, GetFName());
	if (Voice) Voice->Stop();
	Super::EndPlay(Reason);
}

#undef LOCTEXT_NAMESPACE
