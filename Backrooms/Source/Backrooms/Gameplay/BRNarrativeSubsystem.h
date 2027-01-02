// Story state of the whole game. Lives in the GameInstance, so it survives level changes between chapters.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "BRTypes.h"
#include "BRData.h"
#include "BRNarrativeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRNameSignature, FName, Name);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBRFlagSignature, FName, Flag, int32, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBRSimpleSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBRObjectiveSignature, FBRObjective, Objective, bool, bCompleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBRPhoneSignature, FBRPhoneMessage, Message);

UCLASS()
class BACKROOMS_API UBRSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() TMap<FName, int32> Flags;
	UPROPERTY() TMap<FName, int32> ObjectStates;
	UPROPERTY() TArray<FBRPhoneMessage> Messages;
	UPROPERTY() float PhoneSeconds = 0.f;
	/** Seconds already spent in the running step of each sequence */
	UPROPERTY() TMap<FName, float> Timers;
	/** Where the player and the NPCs were */
	UPROPERTY() TMap<FName, FTransform> Places;
	/** Free texts: orders of the NPCs... */
	UPROPERTY() TMap<FName, FString> Notes;
	UPROPERTY() FString Level;
	UPROPERTY() int32 Version = 2;
};

UCLASS()
class BACKROOMS_API UBRNarrativeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category="Backrooms|Narrative", meta=(WorldContext="Context", DisplayName="Get Narrative")) static UBRNarrativeSubsystem* Get(const UObject* Context);

	// --- Flags
	UFUNCTION(BlueprintPure, Category="Backrooms|Narrative") int32 GetFlag(FName Flag) const { return Flags.FindRef(Flag); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Narrative") void SetFlag(FName Flag, int32 Value = 1);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Narrative") void ApplyFlags(const TArray<FBRFlagChange>& Changes);
	UFUNCTION(BlueprintPure, Category="Backrooms|Narrative") bool CheckConditions(const TArray<FBRCondition>& Conditions) const;
	const TMap<FName, int32>& GetFlags() const { return Flags; }

	/** Global named event. Event sequences, dialogues, phone and interactions talk to each other only through these names. */
	UFUNCTION(BlueprintCallable, Category="Backrooms|Narrative") void RaiseEvent(FName Event);

	// --- Items
	static FName ItemFlag(FName Id) { return FName(*(TEXT("Item.") + Id.ToString())); }
	UFUNCTION(BlueprintPure, Category="Backrooms|Items") bool HasItem(FName Id) const { return !Id.IsNone() && GetFlag(ItemFlag(Id)) > 0; }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Items") void GiveItem(FName Id, int32 Count = 1) { SetFlag(ItemFlag(Id), GetFlag(ItemFlag(Id)) + Count); }

	// --- Objectives
	static FName ObjectiveFlag(FName Id) { return FName(*(TEXT("Obj.") + Id.ToString())); }
	UFUNCTION(BlueprintCallable, Category="Backrooms|Objectives") void RegisterObjectives(UBRObjectiveSet* Set);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Objectives") void ActivateObjective(FName Id);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Objectives") void CompleteObjective(FName Id);
	UFUNCTION(BlueprintPure, Category="Backrooms|Objectives") bool IsObjectiveCompleted(FName Id) const { return GetFlag(ObjectiveFlag(Id)) >= 2; }
	const FBRObjective* FindObjective(FName Id) const;
	const TArray<FBRObjective>& GetObjectives() const { return Objectives; }

	// --- State of doors, lights, items... (key = level.actor)
	void SetObjectState(FName Id, int32 State) { ObjectStates.Add(Id, State); }
	bool GetObjectState(FName Id, int32& State) const { if (const int32* S = ObjectStates.Find(Id)) { State = *S; return true; } return false; }
	const TMap<FName, int32>& GetObjectStates() const { return ObjectStates; }

	// --- Extra data that only matters for saving. Written by the actors during OnBeforeSave.
	TMap<FName, float> Timers;
	TMap<FName, FTransform> Places;
	TMap<FName, FString> Notes;

	// --- Phone
	void RegisterPhone(UBRPhoneData* Data);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Phone") void ReceiveMessage(FName Thread, FText Text);
	void SendReply(FName Thread, const FBRPhoneReply& Reply);
	void MarkRead(FName Thread);
	UFUNCTION(BlueprintPure, Category="Backrooms|Phone") int32 CountUnread(FName Thread) const;
	FDateTime GetPhoneTime() const;
	const TArray<FBRPhoneMessage>& GetMessages() const { return Messages; }
	UBRPhoneData* GetPhoneData() const { return PhoneData; }

	// --- Save
	/** Off by default: see the console variable Backrooms.SaveGames */
	UFUNCTION(BlueprintPure, Category="Backrooms|Save") static bool CanSave();
	UFUNCTION(BlueprintCallable, Category="Backrooms|Save") bool SaveState(const FString& Slot);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Save") bool LoadState(const FString& Slot);
	UFUNCTION(BlueprintPure, Category="Backrooms|Save") static bool HasSave(const FString& Slot);
	/** Level the save was made in. Open it first, then call LoadState. */
	UFUNCTION(BlueprintPure, Category="Backrooms|Save") static FString GetSavedLevel(const FString& Slot);
	/** Back to a new game without reloading the level. bObjectsOnly keeps the story variables. */
	UFUNCTION(BlueprintCallable, Category="Backrooms|Save") void ResetState(bool bObjectsOnly = false);

	UPROPERTY(BlueprintAssignable) FBRFlagSignature OnFlagChanged;
	UPROPERTY(BlueprintAssignable) FBRNameSignature OnEvent;
	UPROPERTY(BlueprintAssignable) FBRObjectiveSignature OnObjectiveChanged;
	UPROPERTY(BlueprintAssignable) FBRPhoneSignature OnMessageReceived;
	/** Actors write their timers and places now */
	UPROPERTY(BlueprintAssignable) FBRSimpleSignature OnBeforeSave;
	/** 1st: every actor goes back to how it was placed in the level */
	UPROPERTY(BlueprintAssignable) FBRSimpleSignature OnStateReset;
	/** 2nd: every actor applies the restored state, if it has one */
	UPROPERTY(BlueprintAssignable) FBRSimpleSignature OnStateRestored;

private:
	void ApplyStartValues();

	UPROPERTY() TMap<FName, int32> Flags;
	UPROPERTY() TMap<FName, int32> ObjectStates;
	UPROPERTY() TArray<FBRPhoneMessage> Messages;
	UPROPERTY() TArray<FBRObjective> Objectives;
	UPROPERTY() TObjectPtr<UBRPhoneData> PhoneData;
	float PhoneSeconds = 0.f;
	double PhoneClockStart = 0.0;
};
