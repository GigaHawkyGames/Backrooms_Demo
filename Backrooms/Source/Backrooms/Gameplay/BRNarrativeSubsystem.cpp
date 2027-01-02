#include "BRNarrativeSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

DEFINE_LOG_CATEGORY(LogBRGameplay);

// Decision of 2026-12-30: the game does not write or read saves. Everything is kept in memory while it is running. "Backrooms.SaveGames 1" turns the code on again.
static TAutoConsoleVariable<int32> CVarSaveGames(TEXT("Backrooms.SaveGames"), 0, TEXT("0 = nothing is saved to disk (story kept in memory only), 1 = save and load work"));
bool UBRNarrativeSubsystem::CanSave() { return CVarSaveGames.GetValueOnGameThread() != 0; }

UBRNarrativeSubsystem* UBRNarrativeSubsystem::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBRNarrativeSubsystem>() : nullptr;
}

void UBRNarrativeSubsystem::SetFlag(FName Flag, int32 Value)
{
	if (Flag.IsNone() || (Flags.Contains(Flag) && Flags[Flag] == Value)) return;
	Flags.Add(Flag, Value);
	UE_LOG(LogBRGameplay, Log, TEXT("Flag %s = %d"), *Flag.ToString(), Value);
	OnFlagChanged.Broadcast(Flag, Value);
	if (Objectives.ContainsByPredicate([Flag](const FBRObjective& O) { return O.bOptional && ObjectiveFlag(O.Id) == Flag; }))
	{
		int32 Done = 0;
		for (const FBRObjective& O : Objectives) if (O.bOptional && IsObjectiveCompleted(O.Id)) ++Done;
		SetFlag(TEXT("OptionalDone"), Done); // number of optional objectives completed, for dialogue conditions
	}
}

void UBRNarrativeSubsystem::ApplyFlags(const TArray<FBRFlagChange>& Changes)
{
	for (const FBRFlagChange& C : Changes) SetFlag(C.Flag, C.bAdd ? GetFlag(C.Flag) + C.Value : C.Value);
}

bool UBRNarrativeSubsystem::CheckConditions(const TArray<FBRCondition>& Conditions) const
{
	for (const FBRCondition& C : Conditions)
	{
		const int32 V = GetFlag(C.Flag);
		const bool bOk = C.Compare == EBRCompare::Equal ? V == C.Value : C.Compare == EBRCompare::NotEqual ? V != C.Value
			: C.Compare == EBRCompare::GreaterOrEqual ? V >= C.Value : V < C.Value;
		if (!bOk) return false;
	}
	return true;
}

void UBRNarrativeSubsystem::RaiseEvent(FName Event)
{
	if (Event.IsNone()) return;
	UE_LOG(LogBRGameplay, Log, TEXT("Event %s"), *Event.ToString());
	OnEvent.Broadcast(Event);
}

// ---------------------------------------------------------------- Objectives
const FBRObjective* UBRNarrativeSubsystem::FindObjective(FName Id) const
{
	return Objectives.FindByPredicate([Id](const FBRObjective& O) { return O.Id == Id; });
}

void UBRNarrativeSubsystem::RegisterObjectives(UBRObjectiveSet* Set)
{
	if (!Set) return;
	for (const FBRObjective& O : Set->Objectives)
	{
		if (FindObjective(O.Id)) continue;
		Objectives.Add(O);
		if (O.bActiveAtStart && !Flags.Contains(ObjectiveFlag(O.Id))) ActivateObjective(O.Id);
	}
}

void UBRNarrativeSubsystem::ActivateObjective(FName Id)
{
	const FBRObjective* O = FindObjective(Id);
	if (!O || GetFlag(ObjectiveFlag(Id)) != 0) return;
	const FBRObjective Copy = *O;
	SetFlag(ObjectiveFlag(Id), 1);
	OnObjectiveChanged.Broadcast(Copy, false);
}

void UBRNarrativeSubsystem::CompleteObjective(FName Id)
{
	const FBRObjective* O = FindObjective(Id);
	if (!O || IsObjectiveCompleted(Id)) return;
	const FBRObjective Copy = *O;
	SetFlag(ObjectiveFlag(Id), 2);
	OnObjectiveChanged.Broadcast(Copy, true);
	RaiseEvent(FName(*FString::Printf(TEXT("Obj.%s.Completed"), *Id.ToString())));
	if (!Copy.Unlocks.IsNone()) ActivateObjective(Copy.Unlocks);
}

// ---------------------------------------------------------------- Phone
void UBRNarrativeSubsystem::RegisterPhone(UBRPhoneData* Data)
{
	if (!Data || PhoneData == Data) return;
	PhoneData = Data;
	if (Messages.IsEmpty())
	{
		for (const FBRPhoneThread& T : Data->Threads) for (FBRPhoneMessage M : T.InitialMessages) { M.Thread = T.Id; Messages.Add(M); }
	}
	PhoneClockStart = FPlatformTime::Seconds();
}

FDateTime UBRNarrativeSubsystem::GetPhoneTime() const
{
	const FDateTime Start = PhoneData ? PhoneData->StartTime : FDateTime(2012, 10, 7, 10, 42);
	return Start + FTimespan::FromSeconds(PhoneSeconds + (PhoneClockStart > 0 ? FPlatformTime::Seconds() - PhoneClockStart : 0.0));
}

void UBRNarrativeSubsystem::ReceiveMessage(FName Thread, FText Text)
{
	FBRPhoneMessage M;
	M.Thread = Thread; M.Text = Text; M.Time = FText::FromString(GetPhoneTime().ToString(TEXT("%H:%M")));
	Messages.Add(M);
	OnMessageReceived.Broadcast(M);
}

void UBRNarrativeSubsystem::SendReply(FName Thread, const FBRPhoneReply& Reply)
{
	const FBRPhoneReply Copy = Reply;
	const FName Sent(*(TEXT("Reply.") + Copy.Id.ToString()));
	if (GetFlag(Sent) > 0) return; // each reply is sent only once
	FBRPhoneMessage M;
	M.Thread = Thread; M.Text = Copy.Text; M.bFromPlayer = true; M.bRead = true; M.Time = FText::FromString(GetPhoneTime().ToString(TEXT("%H:%M")));
	Messages.Add(M);
	SetFlag(Sent, 1);
	ApplyFlags(Copy.SetFlags);
	RaiseEvent(Copy.RaiseEvent);
}

void UBRNarrativeSubsystem::MarkRead(FName Thread)
{
	bool bNew = false;
	for (FBRPhoneMessage& M : Messages) if (M.Thread == Thread && !M.bRead) M.bRead = bNew = true;
	if (bNew) RaiseEvent(FName(*(TEXT("Phone.Read.") + Thread.ToString())));
}

int32 UBRNarrativeSubsystem::CountUnread(FName Thread) const
{
	int32 N = 0;
	for (const FBRPhoneMessage& M : Messages) if (!M.bRead && !M.bFromPlayer && (Thread.IsNone() || M.Thread == Thread)) ++N;
	return N;
}

// ---------------------------------------------------------------- Save
bool UBRNarrativeSubsystem::SaveState(const FString& Slot)
{
	if (!CanSave()) return false;
	Timers.Reset(); Places.Reset(); Notes.Reset();
	OnBeforeSave.Broadcast();
	UBRSaveGame* S = NewObject<UBRSaveGame>(this);
	S->Timers = Timers; S->Places = Places; S->Notes = Notes;
	S->Level = GetWorld() ? UWorld::RemovePIEPrefix(GetWorld()->GetMapName()) : FString();
	if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0)) S->Places.Add(TEXT("Player"), FTransform(P->GetControlRotation(), P->GetActorLocation()));
	S->Flags = Flags; S->ObjectStates = ObjectStates; S->Messages = Messages;
	S->PhoneSeconds = (GetPhoneTime() - (PhoneData ? PhoneData->StartTime : FDateTime(2012, 10, 7, 10, 42))).GetTotalSeconds();
	return UGameplayStatics::SaveGameToSlot(S, Slot, 0);
}

bool UBRNarrativeSubsystem::LoadState(const FString& Slot)
{
	if (!CanSave() || !UGameplayStatics::DoesSaveGameExist(Slot, 0)) return false;
	const UBRSaveGame* S = Cast<UBRSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	if (!S) return false;
	OnStateReset.Broadcast();
	Timers = S->Timers; Places = S->Places; Notes = S->Notes;
	Flags = S->Flags; ObjectStates = S->ObjectStates; Messages = S->Messages;
	PhoneSeconds = S->PhoneSeconds; PhoneClockStart = FPlatformTime::Seconds();
	OnStateRestored.Broadcast();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FTransform* Where = Places.Find(TEXT("Player"));
	if (PC && PC->GetPawn() && Where && S->Level == UWorld::RemovePIEPrefix(GetWorld()->GetMapName()))
	{
		PC->GetPawn()->SetActorLocation(Where->GetLocation(), false, nullptr, ETeleportType::TeleportPhysics);
		PC->SetControlRotation(Where->Rotator());
	}
	return true;
}

bool UBRNarrativeSubsystem::HasSave(const FString& Slot) { return CanSave() && UGameplayStatics::DoesSaveGameExist(Slot, 0); }

FString UBRNarrativeSubsystem::GetSavedLevel(const FString& Slot)
{
	const UBRSaveGame* S = HasSave(Slot) ? Cast<UBRSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0)) : nullptr;
	return S ? S->Level : FString();
}

void UBRNarrativeSubsystem::ApplyStartValues()
{
	Messages.Reset();
	if (PhoneData) for (const FBRPhoneThread& T : PhoneData->Threads) for (FBRPhoneMessage M : T.InitialMessages) { M.Thread = T.Id; Messages.Add(M); }
	PhoneSeconds = 0.f; PhoneClockStart = FPlatformTime::Seconds();
	for (const FBRObjective& O : Objectives) if (O.bActiveAtStart) Flags.Add(ObjectiveFlag(O.Id), 1);
}

void UBRNarrativeSubsystem::ResetState(bool bObjectsOnly)
{
	ObjectStates.Reset(); Timers.Reset(); Places.Reset(); Notes.Reset();
	if (!bObjectsOnly) { Flags.Reset(); ApplyStartValues(); }
	OnStateReset.Broadcast();
	OnStateRestored.Broadcast();
}
