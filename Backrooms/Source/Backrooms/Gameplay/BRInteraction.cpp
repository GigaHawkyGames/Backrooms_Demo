#include "BRInteraction.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

const FBRInteractOption* UBRInteractableComponent::FindOption(EBRInputSlot Slot) const
{
	if (!bEnabled) return nullptr;
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	for (const FBRInteractOption& O : Options)
	{
		if (O.Slot == Slot && !O.Verb.IsEmpty() && (!N || N->CheckConditions(O.Conditions))) return &O;
	}
	return nullptr;
}

void UBRInteractableComponent::SetOption(EBRInputSlot Slot, FText Verb)
{
	for (FBRInteractOption& O : Options) if (O.Slot == Slot) { O.Verb = Verb; return; }
	FBRInteractOption& O = Options.AddDefaulted_GetRef();
	O.Slot = Slot; O.Verb = Verb;
}

void UBRInteractableComponent::ClearOption(EBRInputSlot Slot)
{
	for (FBRInteractOption& O : Options) if (O.Slot == Slot) O.Verb = FText::GetEmpty();
}

void UBRInteractableComponent::Trigger(EBRInputSlot Slot, APawn* Pawn)
{
	const FBRInteractOption* Found = FindOption(Slot);
	if (!Found) return;
	const double Now = FPlatformTime::Seconds();
	if (Now - LastUse < 0.12) return;
	LastUse = Now;
	const FBRInteractOption O = *Found; // copy: listeners may change the options
	OnInteract.Broadcast(Slot, Pawn);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->ApplyFlags(O.SetFlags); N->RaiseEvent(O.RaiseEvent); }
}

UBRInteractableComponent* UBRInteractableComponent::Resolve(const FHitResult& Hit)
{
	const AActor* Actor = Hit.GetActor();
	if (!Actor) return nullptr;
	UBRInteractableComponent* Whole = nullptr;
	TInlineComponentArray<UBRInteractableComponent*> All(Actor);
	for (UBRInteractableComponent* I : All)
	{
		if (!I->TargetComponent) { if (!Whole) Whole = I; }
		else if (I->TargetComponent == Hit.GetComponent()) return I;
	}
	return Whole;
}

// ---------------------------------------------------------------- Base actor
ABRInteractiveActor::ABRInteractiveActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Interactable = CreateDefaultSubobject<UBRInteractableComponent>(TEXT("Interactable"));
}

FName ABRInteractiveActor::MakeId(const AActor* Actor, FName Override)
{
	if (!Override.IsNone()) return Override;
	const UObject* World = Actor->GetLevel() ? Actor->GetLevel()->GetOuter() : nullptr;
	return FName(*FString::Printf(TEXT("%s.%s"), World ? *World->GetName() : TEXT("Level"), *Actor->GetName()));
}

void ABRInteractiveActor::SetActorPresent(AActor* Actor, bool bPresent)
{
	if (!Actor) return;
	Actor->SetActorHiddenInGame(!bPresent);
	Actor->SetActorEnableCollision(bPresent);
}

UBRNarrativeSubsystem* ABRInteractiveActor::Story() const { return UBRNarrativeSubsystem::Get(this); }

void ABRInteractiveActor::BeginPlay()
{
	Super::BeginPlay();
	Id = MakeId(this, PersistentId);
	Interactable->OnInteract.AddDynamic(this, &ABRInteractiveActor::HandleInteract);
	if (UBRNarrativeSubsystem* N = Story())
	{
		N->OnStateReset.AddDynamic(this, &ABRInteractiveActor::HandleReset);
		N->OnStateRestored.AddDynamic(this, &ABRInteractiveActor::HandleRestored);
		N->GetObjectState(Id, State); // the level may be loaded again in the same game
	}
	ApplyState(true);
	if (!bInGame) { Interactable->bEnabled = false; SetActorPresent(this, false); }
}

void ABRInteractiveActor::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBRNarrativeSubsystem* N = Story()) { N->OnStateReset.RemoveAll(this); N->OnStateRestored.RemoveAll(this); }
	Super::EndPlay(Reason);
}

void ABRInteractiveActor::SetState(int32 NewState, bool bInstant)
{
	State = NewState;
	if (UBRNarrativeSubsystem* N = Story()) N->SetObjectState(Id, State);
	ApplyState(bInstant);
}

void ABRInteractiveActor::HandleReset() { State = 0; ApplyState(true); }

void ABRInteractiveActor::HandleRestored()
{
	State = 0;
	if (UBRNarrativeSubsystem* N = Story()) N->GetObjectState(Id, State);
	ApplyState(true);
}

void ABRInteractiveActor::Play(USoundBase* Sound, const FVector& At, float Volume, float Pitch) const
{
	if (!Sound) return;
	// a little towards the listener, so that the furniture that holds the object does not muffle it; walls in between still do
	FVector From = At;
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FVector D = Cam->GetCameraLocation() - At;
		From += D.GetSafeNormal() * FMath::Min(22.0, D.Size() * 0.4);
	}
	UGameplayStatics::PlaySoundAtLocation(this, Sound, From, FRotator::ZeroRotator, Volume, Pitch, 0.f, Attenuation, nullptr, this);
}

void ABRInteractiveActor::Hint(const UObject* Context, const FText& Text)
{
	if (ABRPlayerSystems* P = ABRPlayerSystems::Get(Context)) P->ShowHint(Text);
}
