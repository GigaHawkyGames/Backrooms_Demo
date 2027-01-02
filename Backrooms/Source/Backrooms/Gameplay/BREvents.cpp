#include "BREvents.h"
#include "BRDialogueComponent.h"
#include "BRInteractiveActors.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "BRWakeUp.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/LightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

// ================================================================ Actions
bool UBRAction_Delay::IsDone(float Elapsed) { return Elapsed >= Seconds; }

bool UBRAction_WaitFree::IsDone(float Elapsed)
{
	const ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	if (!P) return true;
	if (!P->IsFree()) { FreeSince = -1.f; return false; }
	if (FreeSince < 0.f) FreeSince = Elapsed;
	return Elapsed - FreeSince >= Calm;
}

void UBRAction_OpenPhone::Start(ABREventSequence* Seq) { if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) if (P->GetMode() == EBRMode::Normal) P->PressPhone(); }

void UBRAction_SetFlags::Start(ABREventSequence* Seq) { if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->ApplyFlags(Flags); }
void UBRAction_RaiseEvent::Start(ABREventSequence* Seq) { if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(Event); }

void UBRAction_Dialogue::Start(ABREventSequence* Seq)
{
	Playing = nullptr;
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	if (!N || !P) return;
	for (const FBRConditionalDialogue& D : Dialogues)
	{
		if (D.Dialogue && N->CheckConditions(D.Conditions)) { Playing = D.Dialogue; P->Dialogue->Play(D.Dialogue, Speaker.Get()); return; }
	}
}

bool UBRAction_Dialogue::IsDone(float Elapsed)
{
	const ABRPlayerSystems* P = ABRPlayerSystems::Get(this);
	return !Playing || !P || !P->Dialogue->IsPlaying(Playing);
}

void UBRAction_Objective::Start(ABREventSequence* Seq)
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { if (bComplete) N->CompleteObjective(ObjectiveId); else N->ActivateObjective(ObjectiveId); }
}

bool UBRAction_SetVisible::IsUnseen(const AActor* Actor)
{
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(Actor, 0);
	if (!Cam) return true;
	FVector Center, Extent;
	Actor->GetActorBounds(false, Center, Extent);
	const FVector Eye = Cam->GetCameraLocation();
	const float Dist = FVector::Dist(Eye, Center), Radius = Extent.Size();
	if (Dist <= Radius) return false;
	// half diagonal of the view plus the angular size of the object
	const float Half = Cam->GetFOVAngle() * 0.5f * 1.15f + FMath::RadiansToDegrees(FMath::Asin(Radius / Dist)) + 4.f;
	return FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Cam->GetCameraRotation().Vector(), (Center - Eye) / Dist))) > Half;
}

void UBRAction_SetVisible::Set(bool bShow)
{
	for (const TSoftObjectPtr<AActor>& A : Actors) ABRInteractiveActor::SetActorPresent(A.Get(), bShow);
	bApplied = true;
}

void UBRAction_SetVisible::Start(ABREventSequence* Seq) { bApplied = false; if (!bOnlyWhenUnseen) Set(bVisible); }

bool UBRAction_SetVisible::IsDone(float Elapsed)
{
	if (bApplied) return true;
	for (const TSoftObjectPtr<AActor>& A : Actors) if (A.Get() && !IsUnseen(A.Get())) return false;
	Set(bVisible);
	return true;
}

void UBRAction_SetVisible::Capture() { Initial.Reset(); for (const TSoftObjectPtr<AActor>& A : Actors) Initial.Add(A.Get() && !A->IsHidden()); }
void UBRAction_SetVisible::Reset() { for (int32 i = 0; i < Actors.Num() && Initial.IsValidIndex(i); ++i) ABRInteractiveActor::SetActorPresent(Actors[i].Get(), Initial[i]); }
void UBRAction_SetVisible::ApplyFinal() { Set(bVisible); }

void UBRAction_Lights::Capture()
{
	Initial.Reset();
	for (const TSoftObjectPtr<AActor>& A : Lights)
	{
		if (!A.Get()) continue;
		TInlineComponentArray<ULightComponent*> Comps(A.Get());
		for (ULightComponent* L : Comps) Initial.Add({L, L->Intensity, L->GetLightColor(), L->IsVisible()});
	}
}

void UBRAction_Lights::Reset()
{
	for (const FInitial& I : Initial) if (ULightComponent* L = I.Light.Get()) { L->SetIntensity(I.Intensity); L->SetLightColor(I.Color); L->SetVisibility(I.bVisible); }
}

void UBRAction_Lights::ApplyFinal()
{
	for (const FInitial& I : Initial) if (ULightComponent* L = I.Light.Get())
	{
		L->SetIntensity(I.Intensity * IntensityScale); L->SetVisibility(bOn);
		if (bChangeColor) L->SetLightColor(Color);
	}
}

bool UBRAction_Lights::IsDone(float Elapsed)
{
	if (Elapsed >= Flicker) { ApplyFinal(); return true; }
	const bool bLit = FMath::PerlinNoise1D(Elapsed * 11.f) > -0.15f;
	for (const FInitial& I : Initial) if (ULightComponent* L = I.Light.Get()) L->SetVisibility(bLit);
	return false;
}

void UBRAction_Fade::Start(ABREventSequence* Seq)
{
	if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) { P->Fade(bToBlack, Seconds); if (bLockPlayer) P->SetPlayerLocked(bToBlack); }
}
bool UBRAction_Fade::IsDone(float Elapsed) { return Elapsed >= Seconds; }

void UBRAction_Title::Start(ABREventSequence* Seq) { if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) P->ShowTitle(Date, Title, Seconds); }
bool UBRAction_Title::IsDone(float Elapsed) { return Elapsed >= Seconds; }

void UBRAction_Door::Start(ABREventSequence* Seq)
{
	ABRMover* D = Door.Get();
	if (!D) { UE_LOG(LogBRGameplay, Warning, TEXT("%s: door not found"), *Seq->GetName()); return; }
	if (bUnlock) D->Unlock();
	if (Knocks > 0) D->Knock(Knocks);
	if (bOpen) D->SetOpen(true); else if (bClose) D->SetOpen(false);
}

void UBRAction_PhoneMessage::Start(ABREventSequence* Seq) { if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->ReceiveMessage(Thread, Text); }

void UBRAction_Sound::Start(ABREventSequence* Seq)
{
	if (!Sound) return;
	if (const AActor* A = At.Get()) UGameplayStatics::PlaySoundAtLocation(this, Sound, A->GetActorLocation()); else UGameplayStatics::PlaySound2D(this, Sound);
}

void UBRAction_Hint::Start(ABREventSequence* Seq) { if (ABRPlayerSystems* P = ABRPlayerSystems::Get(this)) P->ShowHint(Text); }

void UBRAction_NPC::Start(ABREventSequence* Seq) { if (ABRCompanion* C = NPC.Get()) C->SetMode(Order, Destination.Get()); }
bool UBRAction_NPC::IsDone(float Elapsed)
{
	const ABRCompanion* C = NPC.Get();
	return !C || (Order != EBRCompanionMode::WalkTo && Order != EBRCompanionMode::Lead) || C->GetMode() != Order || C->HasArrived();
}

void UBRAction_Save::Start(ABREventSequence* Seq)
{
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (!N || !UBRNarrativeSubsystem::CanSave()) return;
	if (bLoad) { N->LoadState(Slot); return; }
	N->SetObjectState(Seq->GetId(), -1); // otherwise loading would run the save again
	N->SaveState(Slot);
}

void UBRAction_WakeUp::Start(ABREventSequence* Seq) { if (ABRWakeUp* W = WakeUp.Get()) W->Play(); }
bool UBRAction_WakeUp::IsDone(float Elapsed) { const ABRWakeUp* W = WakeUp.Get(); return !W || !W->IsPlaying(); }

// ================================================================ Sequence
ABREventSequence::ABREventSequence()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	Area->InitBoxExtent(FVector(100.f));
	Area->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Area->SetCollisionResponseToAllChannels(ECR_Ignore);
	Area->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Area->SetCanEverAffectNavigation(false);
	RootComponent = Area;
}

void ABREventSequence::BeginPlay()
{
	Super::BeginPlay();
	Id = ABRInteractiveActor::MakeId(this, PersistentId);
	for (UBRAction* A : Actions) if (A) A->Capture();
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (!N) return;
	N->OnEvent.AddDynamic(this, &ABREventSequence::HandleEvent);
	N->OnFlagChanged.AddDynamic(this, &ABREventSequence::HandleFlag);
	N->OnStateReset.AddDynamic(this, &ABREventSequence::HandleReset);
	N->OnStateRestored.AddDynamic(this, &ABREventSequence::HandleRestored);
	N->OnBeforeSave.AddDynamic(this, &ABREventSequence::HandleBeforeSave);
	if (bOnEnterArea)
	{
		Area->OnComponentBeginOverlap.AddDynamic(this, &ABREventSequence::HandleOverlap);
		Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	HandleRestored();
	if (bOnLevelStart) GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this] { Run(); }));
}

void ABREventSequence::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this))
	{
		N->OnEvent.RemoveAll(this); N->OnFlagChanged.RemoveAll(this); N->OnStateReset.RemoveAll(this); N->OnStateRestored.RemoveAll(this); N->OnBeforeSave.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

bool ABREventSequence::Run(bool bForce)
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (!N || IsRunning()) return false;
	if (!bForce && ((bOnce && bFinished) || !N->CheckConditions(Conditions))) return false;
	UE_LOG(LogBRGameplay, Log, TEXT("Sequence %s starts"), *GetName());
	StartAction(0);
	return true;
}

void ABREventSequence::Stop() { Index = -1; Background.Reset(); SetActorTickEnabled(false); }

void ABREventSequence::HandleBeforeSave()
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) if (IsRunning()) N->Timers.Add(Id, Elapsed);
}

void ABREventSequence::StartAction(int32 NewIndex)
{
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	while (Actions.IsValidIndex(NewIndex) && !Actions[NewIndex]) ++NewIndex;
	if (!Actions.IsValidIndex(NewIndex))
	{
		Index = -1; bFinished = true;
		SetActorTickEnabled(Background.Num() > 0);
		if (N) N->SetObjectState(Id, -1);
		return;
	}
	Index = NewIndex; Elapsed = 0.f; bSkip = false;
	if (N) N->SetObjectState(Id, Index + 1);
	SetActorTickEnabled(true);
	Actions[Index]->Start(this);
}

void ABREventSequence::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	for (int32 i = Background.Num() - 1; i >= 0; --i)
	{
		FBackground& B = Background[i];
		B.Elapsed += DeltaSeconds;
		if (!Actions.IsValidIndex(B.Action) || !Actions[B.Action] || Actions[B.Action]->IsDone(B.Elapsed)) Background.RemoveAt(i);
	}
	if (Index < 0) { if (Background.IsEmpty()) SetActorTickEnabled(false); return; }
	Elapsed += DeltaSeconds;
	// several instant actions can go through in the same frame
	for (int32 Guard = 0; Guard < 32 && Actions.IsValidIndex(Index); ++Guard)
	{
		const int32 I = Index;
		const bool bDone = Actions[I]->IsDone(Elapsed);
		if (Index != I) return; // the action itself restarted or stopped the sequence
		if (!bDone && Actions[I]->bWait && !bSkip) return;
		if (!bDone && !Actions[I]->bWait) Background.Add({ I, Elapsed });
		StartAction(I + 1);
	}
}

void ABREventSequence::HandleOverlap(UPrimitiveComponent* A, AActor* Other, UPrimitiveComponent* B, int32 I, bool bSweep, const FHitResult& Hit)
{
	const APawn* P = Cast<APawn>(Other);
	if (P && P->IsPlayerControlled()) Run();
}

void ABREventSequence::HandleReset()
{
	Stop(); bFinished = false;
	for (UBRAction* A : Actions) if (A) A->Reset();
}

void ABREventSequence::HandleRestored()
{
	int32 S = 0;
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (!N || !N->GetObjectState(Id, S) || S == 0) return;
	const int32 Done = S < 0 ? Actions.Num() : S - 1;
	for (int32 i = 0; i < Done && i < Actions.Num(); ++i) if (Actions[i]) Actions[i]->ApplyFinal();
	bFinished = S < 0;
	if (S <= 0) return;
	const float* Spent = N->Timers.Find(Id);
	const float Resume = Spent ? *Spent : 0.f;
	StartAction(S - 1); // a running sequence resumes at the step it was on...
	if (Index == S - 1) Elapsed = Resume; // ...and a wait does not start again from zero
}
