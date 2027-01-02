// Shared types of the gameplay systems. Everything narrative is a named integer ("flag"):
//   Item.<Id>  = owned count      Obj.<Id> = 0 inactive / 1 active / 2 completed
//   OptionalDone = how many optional objectives are completed      anything else = free story variable
#pragma once

#include "CoreMinimal.h"
#include "BRTypes.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBRGameplay, Log, All);

UENUM(BlueprintType)
enum class EBRCompare : uint8 { Equal, NotEqual, GreaterOrEqual, Less };

/** "Flag <op> Value". An empty array of conditions is always true. */
USTRUCT(BlueprintType)
struct FBRCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Condition") FName Flag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Condition") EBRCompare Compare = EBRCompare::GreaterOrEqual;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Condition") int32 Value = 1;
};

USTRUCT(BlueprintType)
struct FBRFlagChange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flag") FName Flag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flag") int32 Value = 1;
	/** Add to the current value instead of replacing it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flag") bool bAdd = false;
};

/** Which key triggers an interaction option: Primary = E, Secondary = F */
UENUM(BlueprintType)
enum class EBRInputSlot : uint8 { Primary, Secondary };

UENUM(BlueprintType)
enum class EBRMode : uint8 { Normal, Inspect, Phone, Peephole, Debug, Capsule, Footage };

USTRUCT(BlueprintType)
struct FBRPhoneMessage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FName Thread;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") bool bFromPlayer = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone", meta=(MultiLine=true)) FText Text;
	/** Clock text shown next to the message. Empty = current phone time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") FText Time;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Phone") bool bRead = false;
};
