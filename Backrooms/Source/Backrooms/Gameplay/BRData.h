// Data Assets: all game content (items, dialogues, objectives, phone) is edited here, never in code.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BRTypes.h"
#include "BRData.generated.h"

class UStaticMesh;
class USoundBase;

// ---------------------------------------------------------------- Items
/** One mesh of an item. If AnimFlag is 1 the part moves to AltTransform (lid of a box, lcd of a camera...) */
USTRUCT(BlueprintType)
struct FBRItemPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part") TObjectPtr<UStaticMesh> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part") FTransform Transform;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part") FName AnimFlag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part") FTransform AltTransform;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Part") TArray<FBRCondition> VisibleWhen;
};

UENUM(BlueprintType)
enum class EBRInspectActionType : uint8 { Press, Open, Flip, Read };

/** Extra action while inspecting (key F). The first one whose conditions are met is offered. */
USTRUCT(BlueprintType)
struct FBRInspectAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") EBRInspectActionType Type = EBRInspectActionType::Press;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FText Verb;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TArray<FBRCondition> Conditions;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TArray<FBRFlagChange> SetFlags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FName RaiseEvent;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") FText Hint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action") TObjectPtr<USoundBase> Sound;
};

UCLASS(BlueprintType)
class BACKROOMS_API UBRItemData : public UDataAsset
{
	GENERATED_BODY()
public:
	/** Owned items are the flag Item.<Id> */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item", meta=(MultiLine=true)) FText Description;
	/** True: can be kept (E = Take). False: always goes back to where it was. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") bool bCollectible = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") FName RaiseEventOnTake;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") TArray<FBRItemPart> Parts;
	/** Handling sounds. Empty = the general ones of BP_PlayerSystems */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") TObjectPtr<USoundBase> TakeSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Item") TObjectPtr<USoundBase> PutDownSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inspect") TArray<FBRInspectAction> Actions;
	/** Text shown by a Read action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inspect", meta=(MultiLine=true)) FText ReadText;
	/** Orientation when the inspection starts (X = towards the scene) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inspect") FRotator InspectRotation = FRotator::ZeroRotator;
};

// ---------------------------------------------------------------- Dialogues
USTRUCT(BlueprintType)
struct FBRDialogueChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choice") FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choice") TArray<FBRCondition> Conditions;
	/** Line to jump to. None = next line, End = finish */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choice") FName Next;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choice") TArray<FBRFlagChange> SetFlags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Choice") FName RaiseEvent;
};

USTRUCT(BlueprintType)
struct FBRDialogueLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") FName Id;
	/** Name shown in the subtitle. Empty = inner monologue (italic, no name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") FText Speaker;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line", meta=(MultiLine=true)) FText Text;
	/** Optional. Without audio the time comes from Duration or from the text length */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") TObjectPtr<USoundBase> Audio;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") float Duration = 0.f;
	/** The line is skipped when these are not met */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") TArray<FBRCondition> Conditions;
	/** None = next line in the list, End = finish */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") FName Next;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") TArray<FBRFlagChange> SetFlags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") FName RaiseEvent;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Line") TArray<FBRDialogueChoice> Choices;
};

UCLASS(BlueprintType)
class BACKROOMS_API UBRDialogue : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue") TArray<FBRDialogueLine> Lines;
	/** Named event raised when the conversation ends */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue") FName FinishedEvent;
	/** Interrupts whatever is playing instead of waiting for its turn */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue") bool bInterrupt = false;
	/** True: waits when the player walks away and goes on from the same line when he comes back. False: the person keeps talking and what was not heard is lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Distance") bool bEssential = true;
	/** Distance at which the voice starts to fade and distance at which nothing is heard or read any more */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Distance") float FullVolumeRadius = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Distance") float HearingRadius = 550.f;
	/** The player has to come this much closer than HearingRadius to hear again */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Distance") float ReturnMargin = 90.f;
};

/** Picks a dialogue according to what the player did before. The first match wins. */
USTRUCT(BlueprintType)
struct FBRConditionalDialogue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") TArray<FBRCondition> Conditions;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue") TObjectPtr<UBRDialogue> Dialogue;
};

// ---------------------------------------------------------------- Objectives
USTRUCT(BlueprintType)
struct FBRObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") bool bOptional = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") bool bActiveAtStart = false;
	/** Objective activated when this one is completed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Objective") FName Unlocks;
};

UCLASS(BlueprintType)
class BACKROOMS_API UBRObjectiveSet : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objectives") TArray<FBRObjective> Objectives;
};

// ---------------------------------------------------------------- Phone
USTRUCT(BlueprintType)
struct FBRPhoneReply
{
	GENERATED_BODY()

	/** A sent reply sets the flag Reply.<Id> and is not offered again */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") TArray<FBRCondition> Conditions;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") TArray<FBRFlagChange> SetFlags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FName RaiseEvent;
};

USTRUCT(BlueprintType)
struct FBRPhoneThread
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FText Contact;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") TArray<FBRPhoneMessage> InitialMessages;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") TArray<FBRPhoneReply> Replies;
};

UCLASS(BlueprintType)
class BACKROOMS_API UBRPhoneData : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Phone") TArray<FBRPhoneThread> Threads;
	/** In-game date and time when the chapter starts */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Phone") FDateTime StartTime = FDateTime(2012, 10, 7, 10, 42);
};
