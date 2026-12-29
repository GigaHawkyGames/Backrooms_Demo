#include "BRDialogueComponent.h"
#include "BRNarrativeSubsystem.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UBRDialogueComponent::UBRDialogueComponent() { PrimaryComponentTick.bCanEverTick = true; PrimaryComponentTick.bStartWithTickEnabled = false; }

bool UBRDialogueComponent::IsPlaying(const UBRDialogue* Dialogue) const
{
	if (!Dialogue) return Current != nullptr;
	return Current == Dialogue || Queue.ContainsByPredicate([Dialogue](const FQueued& Q) { return Q.Dialogue == Dialogue; });
}

void UBRDialogueComponent::Play(UBRDialogue* Dialogue, AActor* SpeakerActor)
{
	if (!Dialogue || IsPlaying(Dialogue)) return;
	if (Current && !Dialogue->bInterrupt) { Queue.Add({Dialogue, SpeakerActor}); return; }
	if (Current) Finish();
	Begin(Dialogue, SpeakerActor);
}

void UBRDialogueComponent::StopAll()
{
	Queue.Reset(); ActiveChoices.Reset(); bChoosing = bFar = false; Current = nullptr; Line = -1;
	if (Voice) { Voice->Stop(); Voice = nullptr; }
}

void UBRDialogueComponent::Begin(UBRDialogue* Dialogue, AActor* SpeakerActor)
{
	Current = Dialogue; Speaker = SpeakerActor; Line = -1; bFar = false; Loudness = 1.f;
	SetComponentTickEnabled(true); // no cost while nobody talks
	UE_LOG(LogBRGameplay, Log, TEXT("Dialogue %s"), *Dialogue->GetName());
	GoTo(0);
}

void UBRDialogueComponent::GoTo(int32 Index)
{
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	while (Current && Current->Lines.IsValidIndex(Index) && N && !N->CheckConditions(Current->Lines[Index].Conditions)) ++Index;
	if (!Current || !Current->Lines.IsValidIndex(Index)) { Finish(); return; }

	Line = Index; Selected = 0; bChoosing = false; ActiveChoices.Reset();
	const FBRDialogueLine L = Current->Lines[Index];
	Remaining = L.Duration > 0.f ? L.Duration : FMath::Max(1.6f, 0.9f + 0.052f * L.Text.ToString().Len());
	LineTime = 0.f;
	if (Voice) { Voice->Stop(); Voice = nullptr; }
	if (L.Audio)
	{
		Voice = Speaker.IsValid() ? UGameplayStatics::SpawnSoundAttached(L.Audio, Speaker->GetRootComponent()) : UGameplayStatics::SpawnSound2D(this, L.Audio);
		Remaining = FMath::Max(L.Duration, L.Audio->GetDuration() + 0.25f);
	}
	UE_LOG(LogBRGameplay, Log, TEXT("Subtitle [%s] %s"), *L.Speaker.ToString(), *L.Text.ToString());
	if (N)
	{
		for (const FBRDialogueChoice& C : L.Choices) if (N->CheckConditions(C.Conditions)) ActiveChoices.Add(C);
		N->ApplyFlags(L.SetFlags);
		N->RaiseEvent(L.RaiseEvent);
	}
}

void UBRDialogueComponent::TickComponent(float DeltaTime, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(DeltaTime, Type, Fn);
	if (!Current) { SetComponentTickEnabled(false); return; }
	UpdateDistance();
	// what matters for the story waits for the player; a question always waits
	if (bFar && (Current->bEssential || bChoosing || !ActiveChoices.IsEmpty())) return;
	if (bChoosing) return;
	LineTime += DeltaTime;
	Remaining -= DeltaTime;
	// the options show up a moment after the question, while it can still be read
	if (!ActiveChoices.IsEmpty()) { if (Remaining < 0.8f) bChoosing = true; return; }
	if (Remaining <= 0.f && Current->Lines.IsValidIndex(Line)) Advance(Current->Lines[Line].Next);
}

/** Only for lines said by somebody in the level: the thoughts of the player have no speaker and are always heard */
void UBRDialogueComponent::UpdateDistance()
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bThought = Current->Lines.IsValidIndex(Line) && Current->Lines[Line].Speaker.IsEmpty();
	float D = 0.f;
	if (Pawn && Speaker.IsValid() && !bThought) D = FVector::Dist(Pawn->GetActorLocation(), Speaker->GetActorLocation());
	const bool bWasFar = bFar;
	// two limits, so that standing on the border does not make the text blink
	bFar = D > (bFar ? Current->HearingRadius - Current->ReturnMargin : Current->HearingRadius);
	Loudness = bFar ? 0.f : 1.f - 0.85f * FMath::SmoothStep(Current->FullVolumeRadius, FMath::Max(Current->HearingRadius, Current->FullVolumeRadius + 1.f), D);
	if (Voice) Voice->SetVolumeMultiplier(FMath::Max(Loudness, 0.001f));
	if (bFar == bWasFar) return;
	UE_LOG(LogBRGameplay, Log, TEXT("Dialogue %s: %s"), *Current->GetName(), bFar ? TEXT("out of range") : TEXT("heard again"));
	if (!Current->bEssential) return;
	if (bFar) { if (Voice) Voice->SetPaused(true); return; }
	// back again: the same line goes on; if it was nearly over it stays long enough to be read
	if (Voice) Voice->SetPaused(false);
	if (!Voice && Current->Lines.IsValidIndex(Line)) Remaining = FMath::Max(Remaining, FMath::Min(2.5f, 0.9f + 0.052f * Current->Lines[Line].Text.ToString().Len()));
}

void UBRDialogueComponent::Advance(FName Next)
{
	static const FName End(TEXT("End"));
	if (Next.IsNone()) { GoTo(Line + 1); return; }
	const int32 I = Next == End || !Current ? INDEX_NONE : Current->Lines.IndexOfByPredicate([Next](const FBRDialogueLine& L) { return L.Id == Next; });
	if (I == INDEX_NONE) Finish(); else GoTo(I);
}

void UBRDialogueComponent::Finish()
{
	const UBRDialogue* Done = Current;
	Current = nullptr; Line = -1; bChoosing = false; ActiveChoices.Reset();
	if (Voice) { Voice->Stop(); Voice = nullptr; }
	if (Done) if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(Done->FinishedEvent);
	while (!Current && Queue.Num() > 0)
	{
		const FQueued Q = Queue[0]; Queue.RemoveAt(0);
		if (Q.Dialogue.IsValid()) Begin(Q.Dialogue.Get(), Q.Speaker.Get());
	}
}

void UBRDialogueComponent::MoveSelection(int32 Delta)
{
	if (ActiveChoices.Num() > 0) Selected = (Selected + Delta + ActiveChoices.Num()) % ActiveChoices.Num();
}

void UBRDialogueComponent::Confirm()
{
	if (!IsChoosing() || !ActiveChoices.IsValidIndex(Selected)) return;
	const FBRDialogueChoice C = ActiveChoices[Selected];
	bChoosing = false; ActiveChoices.Reset();
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->ApplyFlags(C.SetFlags); N->RaiseEvent(C.RaiseEvent); }
	if (Current) Advance(C.Next);
}

FText UBRDialogueComponent::GetSpeaker() const { return HasSubtitle() && Current->Lines.IsValidIndex(Line) ? Current->Lines[Line].Speaker : FText::GetEmpty(); }
FText UBRDialogueComponent::GetText() const { return HasSubtitle() && Current->Lines.IsValidIndex(Line) ? Current->Lines[Line].Text : FText::GetEmpty(); }
