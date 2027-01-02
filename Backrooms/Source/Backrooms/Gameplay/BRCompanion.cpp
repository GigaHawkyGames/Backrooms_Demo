#include "BRCompanion.h"
#include "AIController.h"
#include "BRChapter.h"
#include "BRDialogueComponent.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

ABRCompanion::ABRCompanion()
{
	PrimaryActorTick.bCanEverTick = true;
	GetMesh()->bEnableUpdateRateOptimizations = true; // far away it is animated fewer times per second
	GetCapsuleComponent()->InitCapsuleSize(25.f, 88.f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); // seen by the interaction ray
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -90.f), FRotator(0, -90.f, 0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Interactable = CreateDefaultSubobject<UBRInteractableComponent>(TEXT("Interactable"));
	Interactable->MaxDistance = 230.f;
	Footsteps = CreateDefaultSubobject<UBRFootstepComponent>(TEXT("Footsteps"));
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0, 300.f, 0);
	GetCharacterMovement()->MaxAcceleration = 700.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 700.f;
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void ABRCompanion::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	if (IsHidden()) GetCharacterMovement()->DisableMovement();
	Id = ABRInteractiveActor::MakeId(this, NAME_None);
	Interactable->SetOption(EBRInputSlot::Primary, NSLOCTEXT("Backrooms", "Talk", "Talk"));
	Interactable->OnInteract.AddDynamic(this, &ABRCompanion::HandleTalk);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->OnStateReset.AddDynamic(this, &ABRCompanion::HandleReset); N->OnStateRestored.AddDynamic(this, &ABRCompanion::HandleRestored); N->OnBeforeSave.AddDynamic(this, &ABRCompanion::HandleBeforeSave); }
}

void ABRCompanion::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->OnStateReset.RemoveAll(this); N->OnStateRestored.RemoveAll(this); N->OnBeforeSave.RemoveAll(this); }
	Super::EndPlay(Reason);
}

float ABRCompanion::Away(const AActor* Other) const
{
	const FVector D = Other->GetActorLocation() - GetActorLocation();
	return D.Size2D() + FMath::Max(0.f, FMath::Abs(D.Z) - 60.f) * 1.3f;
}

void ABRCompanion::SetMode(EBRCompanionMode NewMode, AActor* Destination)
{
	Mode = NewMode; Goal = Destination; bArrived = false; bHolding = false; Repath = 0.f;
	if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
	bMoving = false;
	UE_LOG(LogBRGameplay, Log, TEXT("%s mode %d"), *GetName(), int32(Mode));
}

void ABRCompanion::HandleReset()
{
	SetMode(EBRCompanionMode::Wait);
	SetActorTransform(StartTransform, false, nullptr, ETeleportType::TeleportPhysics);
}

void ABRCompanion::HandleBeforeSave()
{
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (!N) return;
	N->Places.Add(Id, GetActorTransform());
	N->Notes.Add(Id, FString::Printf(TEXT("%d|%d|%s"), int32(Mode), bArrived ? 1 : 0, Goal.IsValid() ? *Goal->GetName() : TEXT("")));
}

void ABRCompanion::HandleRestored()
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	const FTransform* T = N ? N->Places.Find(Id) : nullptr;
	const FString* Note = N ? N->Notes.Find(Id) : nullptr;
	if (!T || !Note) return;
	SetActorTransform(*T, false, nullptr, ETeleportType::TeleportPhysics);
	TArray<FString> F;
	Note->ParseIntoArray(F, TEXT("|"), false);
	if (F.Num() < 3) return;
	AActor* To = nullptr;
	if (!F[2].IsEmpty()) for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->GetName() == F[2]) { To = *It; break; }
	SetMode(EBRCompanionMode(FCString::Atoi(*F[0])), To);
	bArrived = F[1] == TEXT("1");
}

void ABRCompanion::OpenDoorAhead(const FVector& Where)
{
	const FVector From = GetActorLocation();
	FVector Dir = GetVelocity().GetSafeNormal2D();
	if (Dir.IsNearlyZero()) Dir = (Where - From).GetSafeNormal2D();
	TArray<FHitResult> Hits;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRDoor), false, this);
	GetWorld()->SweepMultiByObjectType(Hits, From, From + Dir * 150.f, FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(14.f), Q);
	for (const FHitResult& H : Hits) if (ABRMover* D = Cast<ABRMover>(H.GetActor()))
	{
		if (D->MoveType == EBRMoveType::Rotate && !D->IsOpen() && !D->IsLocked() && (D->bCanKnock || D->bPassage)) { D->SetOpen(true); Door = D; DoorTime = 0.f; return; }
	}
}

void ABRCompanion::HandleTalk(EBRInputSlot Slot, APawn* Pawn)
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	if (!N || !P) return;
	for (const FBRConditionalDialogue& C : Conversations)
	{
		if (C.Dialogue && N->CheckConditions(C.Conditions)) { P->Dialogue->Play(C.Dialogue, this); return; }
	}
}

void ABRCompanion::Face(const FVector& Where, float DeltaSeconds)
{
	FRotator R = GetActorRotation();
	const float Yaw = (Where - GetActorLocation()).Rotation().Yaw;
	if (FMath::Abs(FMath::FindDeltaAngleDegrees(R.Yaw, Yaw)) < 12.f) return;
	R.Yaw = FMath::FixedTurn(R.Yaw, Yaw, 150.f * DeltaSeconds);
	SetActorRotation(R);
}

/** Nobody sees it: no animation, no steps, no head. The state of the story is not here, so nothing is lost */
void ABRCompanion::Sleep(bool bSleep)
{
	if (bSleep == bAsleep) return;
	bAsleep = bSleep;
	SetActorTickInterval(bSleep ? 0.1f : 0.f);
	TInlineComponentArray<UActorComponent*> All(this);
	for (UActorComponent* C : All) if (C->IsA<USkeletalMeshComponent>() || C->IsA<UBRHeadComponent>() || C->IsA<UBRFootstepComponent>()) C->SetComponentTickEnabled(!bSleep);
}

void ABRCompanion::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	AAIController* AI = Cast<AAIController>(GetController());
	if (!Player || !AI) return;
	// not in the story yet: no floor under the feet, because it has no collision either
	Sleep(IsHidden());
	if (IsHidden()) { if (GetCharacterMovement()->MovementMode != MOVE_None) GetCharacterMovement()->DisableMovement(); return; }
	if (GetCharacterMovement()->MovementMode == MOVE_None) GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	const float ToPlayer = Away(Player);

	const AActor* Target = nullptr;
	float Accept = 40.f;
	if (Mode == EBRCompanionMode::Follow)
	{
		Accept = FollowDistance;
		// a margin avoids starting and stopping all the time
		if (ToPlayer > (bMoving ? FollowDistance : FollowDistance + 70.f)) Target = Player;
		GetCharacterMovement()->MaxWalkSpeed = ToPlayer > RunDistance ? RunSpeed : WalkSpeed;
	}
	else if ((Mode == EBRCompanionMode::WalkTo || Mode == EBRCompanionMode::Lead) && Goal.IsValid() && !bArrived)
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		if (FVector::Dist2D(Goal->GetActorLocation(), GetActorLocation()) < 60.f && FMath::Abs(Goal->GetActorLocation().Z - GetActorLocation().Z) < 150.f)
		{
			bArrived = true; bHolding = false;
			if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(ArrivedEvent);
		}
		else if (Mode == EBRCompanionMode::Lead && ToPlayer > (bHolding ? ResumeDistance : WaitDistance))
		{
			if (!bHolding)
			{
				bHolding = true;
				ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
				if (P && !P->Dialogue->IsPlaying()) P->Dialogue->Play(LeftBehindDialogue, this);
			}
		}
		else { bHolding = false; Target = Goal.Get(); }
	}

	if (!Target)
	{
		if (bMoving) { AI->StopMovement(); bMoving = false; }
		if (ToPlayer < 900.f) Face(Player->GetActorLocation(), DeltaSeconds);
		return;
	}
	if (ABRMover* D = Door.Get())
	{
		DoorTime += DeltaSeconds;
		if (!D->IsOpen() || D->GetOpenAlpha() > 0.95f || DoorTime > 6.f) { Door = nullptr; Repath = 0.f; }
		else
		{
			if (bMoving) { AI->StopMovement(); bMoving = false; }
			const UPrimitiveComponent* By = D->IsBlocked() ? D->GetBlockedBy() : nullptr;
			if (By && By->GetOwner() == this) AddMovementInput((GetActorLocation() - D->GetActorLocation()).GetSafeNormal2D(), 0.6f, true);
			return;
		}
	}
	DoorCheck -= DeltaSeconds;
	if (bOpensDoors && DoorCheck <= 0.f) { DoorCheck = 0.2f; OpenDoorAhead(Target->GetActorLocation()); }
	Repath -= DeltaSeconds;
	if (!bMoving || Repath <= 0.f)
	{
		Repath = 0.5f; bMoving = true;
		AI->MoveToLocation(Target->GetActorLocation(), Accept * 0.6f, false, true, true);
	}
}
