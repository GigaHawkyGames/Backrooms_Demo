// What the camcorder records. While it records, the picture is copied at 15 images per second, compressed in the background and kept in memory:
// what is played afterwards is really what the player filmed. Key moments are places of the level (ABRFilmPoint) listed in a data asset (UBRFilmList).
//   Film.<Id> = 1 when the key moment has been filmed. Events: Film.<Id>.Start and Film.<Id>.Done
#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include <atomic>
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BRTypes.h"
#include "BRFootage.generated.h"

class ABRPlayerSystems;
class UTexture2D;
class UTextureRenderTarget2D;

USTRUCT(BlueprintType)
struct FBRFilmEntry
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Film") FName Id;
	/** Shown in the camcorder once it has been filmed. Before that there is only a question mark */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Film") FText Title;
	/** How long it has to be in the picture */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Film") float Seconds = 6.f;
};

/** The key moments of a map, in the order of the menu. Lists of several maps are added one after the other. */
UCLASS(BlueprintType)
class BACKROOMS_API UBRFilmList : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") TArray<FBRFilmEntry> Moments;
};

/** Something worth filming. Put it on the thing (or attach it to a character) and write the Id of the list. */
UCLASS()
class BACKROOMS_API ABRFilmPoint : public AActor
{
	GENERATED_BODY()
public:
	ABRFilmPoint();
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") FName Id;
	/** Size of the thing: the sphere seen in the editor */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") float Radius = 40.f;
	/** Without zoom. With zoom it can be filmed from further away */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") float MaxDistance = 700.f;
	/** Part of the picture, from the middle, where it has to be. 1 = up to the edges */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") float Frame = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Film") bool bEnabled = true;
	/** Only from this moment of the story on */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") TArray<FBRCondition> Conditions;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") TArray<FBRFlagChange> SetFlags;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Film") FName RaiseEvent;

	/** Looked at from Eye, with half of the picture = Half (tangents). Also checks that nothing is in front */
	bool IsInPicture(const FTransform& Eye, FVector2D Half, float Zoom, const AActor* Player) const;
	virtual void OnConstruction(const FTransform& T) override;
protected:
	UPROPERTY(VisibleAnywhere, Category="Film") TObjectPtr<class USphereComponent> Sphere;
};

/** Compressed images waiting on the disk while the game is open. The file goes away with the last recording that uses it */
class FBRFilmFile
{
public:
	FBRFilmFile();
	~FBRFilmFile();
	/** Any thread. Place where it was written, below 0 = the disk is full */
	int64 Add(const TArray64<uint8>& Data);
	bool Read(int64 At, int64 Size, TArray64<uint8>& Out);
	int64 GetSize() const { return Size; }
	static FString Folder();
private:
	FString Path;
	TUniquePtr<class IFileHandle> In, Out;
	FCriticalSection Lock;
	std::atomic<int64> Size = 0;
	int64 Known = 0;
};

struct FBRClipFrame { float Time = 0.f; TSharedPtr<FBRFilmFile, ESPMode::ThreadSafe> File; int64 At = 0, Size = 0; };

/** One recording. The images are shared: a key moment filmed during a recording of the player does not take memory twice */
struct FBRClip
{
	/** None = the player's own */
	FName Id;
	FText Title;
	FDateTime Stamp;
	int32 Number = 0;
	/** Moment of the film clock where it begins and ends */
	double From = 0.0, To = TNumericLimits<double>::Max();
	float Length = 0.f;
	bool bNew = true;
	TArray<FBRClipFrame> Frames;
	bool IsOpen() const { return To == TNumericLimits<double>::Max(); }
	int64 Bytes() const { int64 N = 0; for (const auto& F : Frames) N += F.Size; return N; }
};
using FBRClipPtr = TSharedPtr<FBRClip>;

UCLASS()
class BACKROOMS_API UBRFootageSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintPure, Category="Film", meta=(WorldContext="Context", DisplayName="Get Footage")) static UBRFootageSubsystem* Get(const UObject* Context);
	static FName FilmFlag(FName Id) { return FName(*(TEXT("Film.") + Id.ToString())); }
	/** Largest size of the images. They have the size of the view, never more than this */
	enum : int32 { MaxWidth = 1920, MaxHeight = 1080, StillWidth = 640, StillHeight = 360 };

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	void RegisterList(const UBRFilmList* List);
	/** Called once per frame by ABRPlayerSystems */
	void Update(ABRPlayerSystems* S, float Dt);
	/** The record button. True = it was handled here */
	void PressRecord(ABRPlayerSystems* S);
	/** Ends whatever is being recorded. The recording of the player is kept, a key moment that was not complete is lost */
	void Finish(ABRPlayerSystems* S);
	/** The story went back to the beginning: what no longer happened is not in the camcorder either */
	void HandleReset(const UObject* Context);

	const TArray<FBRFilmEntry>& GetMoments() const { return Moments; }
	FBRClipPtr FindMoment(FName Id) const { return Filmed.FindRef(Id); }
	/** Newest first */
	const TArray<FBRClipPtr>& GetOwn() const { return Own; }
	FBRClipPtr GetLast() const { return Last; }

	// --- for the picture of the viewfinder
	/** 0..1; below 0 = nothing to film */
	UFUNCTION(BlueprintPure, Category="Film") float GetProgress() const;
	/** Seconds since the last key moment was complete */
	UFUNCTION(BlueprintPure, Category="Film") float GetSinceDone() const { return SinceDone; }
	float GetSinceStart() const { return SinceStart; }
	UFUNCTION(BlueprintPure, Category="Film") bool IsAutomatic() const { return bAuto; }

	// --- playing. One clip at a time
	void Open(const FBRClipPtr& Clip);
	void Close();
	void SetPlaying(bool b);
	void Seek(float Seconds) { PlayTime = Seconds; Shown = -1; }
	UFUNCTION(BlueprintPure, Category="Film") bool IsPlaying() const { return bPlaying; }
	UFUNCTION(BlueprintPure, Category="Film") float GetPlayTime() const { return PlayTime; }
	UTexture2D* GetScreen() const { return bScreenReady ? Screen.Get() : nullptr; }
	/** Still image of a clip for the list. Null while it is being prepared */
	UTexture2D* GetStill(const FBRClipPtr& Clip);

	// --- tests
	UFUNCTION(BlueprintPure, Category="Film") int32 CountOwn() const { return Own.Num(); }
	UFUNCTION(BlueprintPure, Category="Film") int32 CountFilmed() const { return Filmed.Num(); }
	UFUNCTION(BlueprintPure, Category="Film") int32 CountFrames(FName Moment, int32 OwnIndex) const;
	UFUNCTION(BlueprintPure, Category="Film") float GetClipLength(FName Moment, int32 OwnIndex) const;
	UFUNCTION(BlueprintPure, Category="Film") float GetMegabytes() const;
	UFUNCTION(BlueprintPure, Category="Film") int32 GetShownFrame() const { return Shown; }
	/** Writes one image of a recording to a file, exactly as it was kept */
	UFUNCTION(BlueprintCallable, Category="Film") bool ExportFrame(FName Moment, int32 OwnIndex, float Seconds, const FString& Path) const;
	/** Width of the images of a recording */
	UFUNCTION(BlueprintPure, Category="Film") int32 GetShownWidth() const { return Screen ? Screen->GetSizeX() : 0; }

private:
	struct FDecoded { TWeakPtr<FBRClip> Clip; int32 Frame = -1; bool bStill = false; FIntPoint Size = FIntPoint::ZeroValue; TArray64<uint8> Pixels; };
	FBRClipPtr NewClip(FName Id) const;
	void CloseClip(FBRClipPtr& Clip, bool bKeep);
	void Collect();
	void Trim();
	void Decode(const FBRClipPtr& Clip, int32 Frame, bool bStill);
	static UTexture2D* MakeTexture(FIntPoint Size);
	static void Upload(UTexture2D* T, TArray64<uint8>&& Pixels);

	UPROPERTY(Transient) TArray<FBRFilmEntry> Moments;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Screen;
	UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Stills;
	TArray<TWeakPtr<FBRClip>> StillOf;
	TMap<FName, FBRClipPtr> Filmed;
	TArray<FBRClipPtr> Own;
	/** Being recorded, or closed a moment ago: their last images are still on the way */
	TArray<FBRClipPtr> Receiving;
	FBRClipPtr Tape, Moment, Last, Playing;
	TWeakObjectPtr<ABRFilmPoint> Target;
	TSharedPtr<class FBRFilmView, ESPMode::ThreadSafe> View;
	TSharedPtr<class FBRFilmQueue, ESPMode::ThreadSafe> Queue;
	double Clock = 0.0, NextGrab = 0.0;
	float Progress = 0.f, Needed = 1.f, Lost = 0.f, SinceDone = 100.f, SinceStart = 100.f, PlayTime = 0.f;
	int32 Counter = 0, Shown = -1, Asked = -1;
	bool bAuto = false, bPlaying = false, bScreenReady = false;
};
