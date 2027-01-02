#include "BRWakeUp.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "BRWakeUp"

// ================================================================ Alarm clock
ABRAlarmClock::ABRAlarmClock()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCanEverAffectNavigation(false);
	Ring = CreateDefaultSubobject<UAudioComponent>(TEXT("Ring"));
	Ring->SetupAttachment(RootComponent);
	Ring->bAutoActivate = false;
}

void ABRAlarmClock::BeginPlay()
{
	Ring->SetSound(RingSound);
	Ring->AttenuationSettings = Attenuation;
	const int32 Slot = Mesh->GetMaterialIndex(DisplaySlot);
	if (Slot != INDEX_NONE) Display = Mesh->CreateDynamicMaterialInstance(Slot);
	Super::BeginPlay();
	PrimaryActorTick.TickInterval = 0.1f;
	SetActorTickEnabled(true);
	ShowTime();
}

void ABRAlarmClock::ShowTime()
{
	const UBRNarrativeSubsystem* N = Story();
	if (!Display || !N) return;
	const FDateTime D = N->GetPhoneTime();
	const int32 V[] = { D.GetHour() / 10, D.GetHour() % 10, D.GetMinute() / 10, D.GetMinute() % 10 };
	for (int32 i = 0; i < 4; ++i) Display->SetScalarParameterValue(*FString::Printf(TEXT("D%d"), i + 1), i == 0 && V[0] == 0 ? 10.f : V[i]); // 10 = empty
	const float T = FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.f);
	Display->SetScalarParameterValue(TEXT("Dots"), T < 0.5f ? 1.f : 0.f);
	// the whole display blinks while it rings
	Display->SetScalarParameterValue(TEXT("Light"), IsRinging() && T > 0.75f ? 0.25f : 1.f);
}

void ABRAlarmClock::Use(EBRInputSlot Slot, APawn* Pawn)
{
	if (!IsRinging()) return;
	SetState(2);
	Play(OffSound, GetActorLocation());
	if (UBRNarrativeSubsystem* N = Story()) N->RaiseEvent(OffEvent);
}

void ABRAlarmClock::ApplyState(bool bInstant)
{
	const bool bRing = IsRinging();
	if (bRing) { if (!Ring->IsPlaying()) Ring->Play(); Interactable->SetOption(EBRInputSlot::Primary, LOCTEXT("Off", "Turn off the alarm")); }
	else { Ring->Stop(); Interactable->ClearOption(EBRInputSlot::Primary); }
	ShowTime();
}

void ABRAlarmClock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ShowTime();
}

// ================================================================ Wake up
ABRWakeUp::ABRWakeUp()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // after the pose, before the camera of this frame
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Blanket = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Blanket"));
	Blanket->SetupAttachment(RootComponent);
	Blanket->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blanket->SetCanEverAffectNavigation(false);
	Blanket->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetUsingAbsoluteLocation(true);
	Camera->SetUsingAbsoluteRotation(true);
	Camera->SetUsingAbsoluteScale(true);
#if WITH_EDITORONLY_DATA
	if (UArrowComponent* Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"))) Arrow->SetupAttachment(RootComponent);
#endif
	Eyelids = { {0, 1}, {0.45f, 1}, {0.85f, 0.45f}, {1.0f, 0.55f}, {1.2f, 1}, {1.32f, 1}, {1.75f, 0.2f}, {2.1f, 0.1f}, {2.3f, 0.75f}, {2.5f, 0.06f}, {2.9f, 0},
		{5.75f, 0}, {6.15f, 0.4f}, {6.6f, 0.46f}, {7.0f, 0.1f}, {7.25f, 0}, {7.4f, 0.8f}, {7.55f, 0} };
}

void ABRWakeUp::BeginPlay()
{
	Super::BeginPlay();
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->OnStateReset.AddDynamic(this, &ABRWakeUp::HandleReset);
	if (!bPlaying) ShowOpenBed();
}

void ABRWakeUp::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->OnStateReset.RemoveAll(this);
	Super::EndPlay(Reason);
}

float ABRWakeUp::GetTime() const { return bPlaying && Body.IsValid() ? Body->GetMesh()->GetPosition() : 0.f; }

/** Bed as it stays after getting up: last frame of the blanket, no cost per frame */
void ABRWakeUp::ShowOpenBed()
{
	if (!BlanketAnim) return;
	Blanket->PlayAnimation(BlanketAnim, false);
	Blanket->SetPosition(BlanketAnim->GetPlayLength(), false);
	Blanket->SetPlayRate(0.f);
}

void ABRWakeUp::Play()
{
	if (bPlaying) Finish(false);
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ACharacter* C = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!C || !BodyAnim) return;
	if (P)
	{
		P->ReturnToGame();
		P->PutCamcorderAway();
		if (bSleepwear) P->SetClothes(1);
		P->SetPlayerLocked(true);
		P->UseFirstPerson();
	}
	Body = C;
	bPlaying = true;
	NextSound = 0;
	// the capsule waits where the character will stand; it does not move or collide its way out during the animation
	C->GetCharacterMovement()->StopMovementImmediately();
	C->GetCharacterMovement()->DisableMovement();
	C->SetActorLocationAndRotation(GetActorLocation() + FVector(0, 0, C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.f), FRotator(0, GetActorRotation().Yaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
	PC->SetControlRotation(FRotator(0, GetActorRotation().Yaw, 0));
	USkeletalMeshComponent* M = C->GetMesh();
	SavedAnimClass = M->GetAnimClass();
	AddTickPrerequisiteComponent(M);
	M->PlayAnimation(BodyAnim, false);
	M->SetPlayRate(PlayRate);
	if (BlanketAnim) { Blanket->PlayAnimation(BlanketAnim, false); Blanket->SetPlayRate(PlayRate); }
	if (PC->PlayerCameraManager) Camera->SetFieldOfView(PC->PlayerCameraManager->GetFOVAngle());
	M->TickAnimation(0.f, false);
	M->RefreshBoneTransforms();
	UpdateCamera();
	PC->SetViewTarget(this);
	if (ABRAlarmClock* A = Alarm.Get()) A->StartRinging();
	if (P) { P->SetEyelids(Eyelids.Num() ? Eyelids[0].Y : 0.f); P->ShowSkip(6.f); }
	SetActorTickEnabled(true);
}

void ABRWakeUp::UpdateCamera()
{
	if (!Body.IsValid()) return;
	const FTransform T = CameraOffset * Body->GetMesh()->GetSocketTransform(HeadBone);
	Camera->SetWorldLocationAndRotation(T.GetLocation(), T.GetRotation());
}

void ABRWakeUp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bPlaying) { SetActorTickEnabled(false); return; }
	if (!Body.IsValid()) { Finish(false); return; }
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) { Skip(); return; }
	const float T = GetTime();
	UpdateCamera();
	if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this))
	{
		float Lid = 0.f;
		for (int32 i = 0; i + 1 < Eyelids.Num(); ++i) if (T >= Eyelids[i].X && T <= Eyelids[i + 1].X)
		{
			Lid = FMath::Lerp(Eyelids[i].Y, Eyelids[i + 1].Y, FMath::SmoothStep(Eyelids[i].X, Eyelids[i + 1].X, double(T)));
			break;
		}
		P->SetEyelids(Lid);
	}
	for (; Sounds.IsValidIndex(NextSound) && T >= Sounds[NextSound].Time; ++NextSound)
		if (Sounds[NextSound].Sound) UGameplayStatics::PlaySound2D(this, Sounds[NextSound].Sound, Sounds[NextSound].Volume);
	if (T >= BodyAnim->GetPlayLength() - 0.01f) Finish(true);
}

void ABRWakeUp::Skip()
{
	if (!bPlaying) return;
	Finish(true);
	// straight to the player's camera: a short fade hides the cut from the bed
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->GetPawn()) return;
	PC->SetViewTarget(PC->GetPawn());
	if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, 0.6f, FLinearColor::Black);
}

void ABRWakeUp::Finish(bool bRaiseEvent)
{
	if (!bPlaying) return;
	bPlaying = false;
	SetActorTickEnabled(false);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (ACharacter* C = Body.Get())
	{
		USkeletalMeshComponent* M = C->GetMesh();
		RemoveTickPrerequisiteComponent(M);
		M->SetPlayRate(1.f);
		M->SetAnimInstanceClass(SavedAnimClass); // the last frame is the first frame of the idle
		C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		if (PC)
		{
			PC->SetControlRotation(FRotator(0, GetActorRotation().Yaw, 0));
			if (PC->GetViewTarget() == this) PC->SetViewTargetWithBlend(C, bRaiseEvent ? CameraBlend : 0.f, VTBlend_EaseInOut, 2.f);
		}
	}
	Body.Reset();
	if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) { P->SetEyelids(0.f); P->ShowSkip(0.f); P->SetPlayerLocked(false); }
	ShowOpenBed();
	if (!bRaiseEvent) return;
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(FinishedEvent);
}

void ABRWakeUp::HandleReset() { Finish(false); }

#undef LOCTEXT_NAMESPACE
