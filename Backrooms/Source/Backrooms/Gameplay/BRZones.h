#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BRZones.generated.h"

class ABRMover;
class APostProcessVolume;
class ULevelStreaming;

/** Part of the chapter that lives in its own level. Only scenery goes there: doors, switches, chores, story and lamps stay in the main map, so nothing loses its state. */
USTRUCT(BlueprintType)
struct FBRZone
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") TSoftObjectPtr<UWorld> Level;
	/** Loads as soon as the camera is in one of these */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") TArray<FBox> Load;
	/** Stays while the camera is in one of these. Wider than Load, so that it does not load and unload at the border */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") TArray<FBox> Keep;
	/** Places where the player stands on this level: getting there before it is ready waits for it instead of falling */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") TArray<FBox> Solid;
	/** Story variables that keep it loaded wherever the player is */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") TArray<FName> KeepFlags;
	/** Seconds outside Keep before unloading */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zone") float UnloadDelay = 12.f;
};

USTRUCT(BlueprintType)
struct FBRZoneLamp
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp") TObjectPtr<AActor> Lamp;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamp") FName Room;
};

/** From inside this box, only these lamps reach anything that can be seen (measured with rays, all the doors open) */
USTRUCT(BlueprintType)
struct FBRLampCell
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") FName Room;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") FBox Box = FBox(ForceInit);
	/** Indices in Lamps */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") TArray<int32> Lamps;
};

/** Room behind solid doors: with them shut, no light goes in or out */
USTRUCT(BlueprintType)
struct FBRRoomDoors
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") FName Room;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") TArray<TObjectPtr<ABRMover>> Doors;
};

/**
 * Decides which parts of the chapter are loaded and which lamps are worth rendering.
 * "BR.Zones 1" in the console shows it on screen; the debug panel shows it too.
 */
UCLASS()
class BACKROOMS_API ABRZoneDirector : public AActor
{
	GENERATED_BODY()
public:
	ABRZoneDirector();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zones") TArray<FBRZone> Zones;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") TArray<FBRZoneLamp> Lamps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") TArray<FBRLampCell> Cells;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") TArray<FBRRoomDoors> RoomDoors;
	/** Lamps rest this long after they stop being needed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Lamps") float LampDelay = 1.f;
	/** Volumes used once while the eyes are still closed, so that their first use does not stop the game later */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category="Zones") TArray<TObjectPtr<APostProcessVolume>> WarmUp;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Zones") float WarmUpTime = 0.4f;

	static ABRZoneDirector* Get(const UObject* Context);
	/** True when everything this place needs is on screen */
	UFUNCTION(BlueprintPure, Category="Zones") bool IsReady(FVector Place) const;
	UFUNCTION(BlueprintPure, Category="Zones") FString Describe() const;
	/** 0 unloaded, 1 loading, 2 loaded, 3 visible */
	UFUNCTION(BlueprintPure, Category="Zones") int32 GetZoneState(FName Name) const;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void UpdateZones(const FVector& Eye, const FVector& Feet, float Step);
	void UpdateLamps(const FVector& Eye, bool bAll);
	bool Leads(FName From, FName To) const;

	UPROPERTY(Transient) TArray<TObjectPtr<ULevelStreaming>> Streams;
	TArray<float> Away, Rest, Wanted;
	TArray<bool> Hidden;
	float Age = 0.f;
	int32 Lit = 0;
};
