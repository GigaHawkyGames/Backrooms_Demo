#include "BRZones.h"
#include "BRInteractiveActors.h"
#include "BRNarrativeSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/LevelStreaming.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarShow(TEXT("BR.Zones"), 0, TEXT("1 = zones and lamps on screen"));
static TAutoConsoleVariable<int32> CVarLamps(TEXT("BR.Zones.Lamps"), 1, TEXT("0 = every lamp always on, to compare"));
static TAutoConsoleVariable<int32> CVarAll(TEXT("BR.Zones.All"), 0, TEXT("1 = every zone loaded, to compare"));

static bool InAny(const TArray<FBox>& Boxes, const FVector& P) { for (const FBox& B : Boxes) if (B.IsInsideOrOn(P)) return true; return false; }

ABRZoneDirector::ABRZoneDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ABRZoneDirector* ABRZoneDirector::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	if (W) for (TActorIterator<ABRZoneDirector> It(W); It; ++It) return *It;
	return nullptr;
}

void ABRZoneDirector::BeginPlay()
{
	Super::BeginPlay();
	Away.Init(0.f, Zones.Num()); Wanted.Init(0.f, Zones.Num()); Rest.Init(0.f, Lamps.Num()); Hidden.Init(false, Lamps.Num());
	for (const FBRZone& Z : Zones)
	{
		ULevelStreaming* Found = nullptr;
		// Play in the editor renames both sides (UEDPIE_0_...): compare the plain names
		const FString Short = UWorld::RemovePIEPrefix(FPackageName::GetShortName(Z.Level.GetLongPackageName()));
		for (ULevelStreaming* L : GetWorld()->GetStreamingLevels())
			if (L && UWorld::RemovePIEPrefix(FPackageName::GetShortName(L->GetWorldAssetPackageFName())) == Short) { Found = L; break; }
		if (!Found) UE_LOG(LogTemp, Error, TEXT("BRZones: %s is not a level of this map"), *Z.Name.ToString());
		Streams.Add(Found);
	}
	for (APostProcessVolume* V : WarmUp) if (V) V->bUnbound = true;
}

void ABRZoneDirector::EndPlay(const EEndPlayReason::Type Reason)
{
	for (int32 i = 0; i < Lamps.Num(); ++i) if (Hidden.IsValidIndex(i) && Hidden[i] && Lamps[i].Lamp) Lamps[i].Lamp->SetActorHiddenInGame(false);
	Super::EndPlay(Reason);
}

void ABRZoneDirector::Tick(float Dt)
{
	Super::Tick(Dt);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) return;
	Age += Dt;
	if (WarmUp.Num() && Age > WarmUpTime) { for (APostProcessVolume* V : WarmUp) if (V) V->bUnbound = false; WarmUp.Reset(); }
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	UpdateZones(Eye, PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : Eye, Dt);
	UpdateLamps(Eye, CVarLamps.GetValueOnGameThread() == 0);
#if !UE_BUILD_SHIPPING
	if (CVarShow.GetValueOnGameThread() && GEngine) GEngine->AddOnScreenDebugMessage(uint64(GetUniqueID()), 0.3f, FColor(180, 230, 255), Describe(), false);
#endif
}

void ABRZoneDirector::UpdateZones(const FVector& Eye, const FVector& Feet, float Step)
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	bool bWait = false;
	for (int32 i = 0; i < Zones.Num(); ++i)
	{
		ULevelStreaming* L = Streams[i]; if (!L) continue;
		const FBRZone& Z = Zones[i];
		bool bHold = CVarAll.GetValueOnGameThread() != 0;
		if (N) for (const FName F : Z.KeepFlags) bHold |= N->GetFlag(F) != 0;
		// the body counts as well as the eyes: the peephole and the events move only the camera
		const bool bIn = bHold || InAny(Z.Load, Eye) || InAny(Z.Load, Feet), bStay = bIn || InAny(Z.Keep, Eye) || InAny(Z.Keep, Feet);
		Away[i] = bStay ? 0.f : Away[i] + Step;
		if (bIn && !L->ShouldBeLoaded()) { L->SetShouldBeLoaded(true); L->SetShouldBeVisible(true); Wanted[i] = GetWorld()->GetTimeSeconds(); UE_LOG(LogTemp, Log, TEXT("BRZones: %s loads"), *Z.Name.ToString()); }
		else if (L->ShouldBeLoaded() && Away[i] > Z.UnloadDelay) { L->SetShouldBeVisible(false); L->SetShouldBeLoaded(false); UE_LOG(LogTemp, Log, TEXT("BRZones: %s unloads"), *Z.Name.ToString()); }
		if (Wanted[i] > 0.f && L->IsLevelVisible()) { UE_LOG(LogTemp, Log, TEXT("BRZones: %s ready after %.2f s"), *Z.Name.ToString(), GetWorld()->GetTimeSeconds() - Wanted[i]); Wanted[i] = 0.f; }
		if (InAny(Z.Solid, Feet) && !L->IsLevelVisible()) bWait = true;
	}
	if (bWait) { UE_LOG(LogTemp, Log, TEXT("BRZones: waits for the ground")); GetWorld()->FlushLevelStreaming(EFlushLevelStreamingType::Full); }
}

/** Can light go from one room to the other? Only a shut door on the way stops it. */
bool ABRZoneDirector::Leads(FName From, FName To) const
{
	if (From == To) return true;
	for (const FBRRoomDoors& R : RoomDoors) if (R.Room == From || R.Room == To)
	{
		bool bOpen = false;
		for (const ABRMover* D : R.Doors) bOpen |= !D || D->IsOpen() || D->GetOpenAlpha() > 0.f;
		if (!bOpen) return false;
	}
	return true;
}

void ABRZoneDirector::UpdateLamps(const FVector& Eye, bool bAll)
{
	TBitArray<> Need(false, Lamps.Num());
	bool bInside = false;
	for (const FBRLampCell& C : Cells) if (C.Box.IsInsideOrOn(Eye))
	{
		bInside = true;
		for (const int32 i : C.Lamps) if (Lamps.IsValidIndex(i) && !Need[i]) Need[i] = Leads(C.Room, Lamps[i].Room);
	}
	Lit = 0;
	const float Step = PrimaryActorTick.TickInterval;
	for (int32 i = 0; i < Lamps.Num(); ++i)
	{
		AActor* A = Lamps[i].Lamp; if (!A) continue;
		const bool bNeed = bAll || !bInside || Need[i];
		Rest[i] = bNeed ? 0.f : Rest[i] + Step;
		// hidden actor: the switch owns "hidden in game" of the lamp and the events own its visibility, neither notices
		const bool bHide = !bNeed && (Hidden[i] || Rest[i] >= LampDelay);
		if (bHide != Hidden[i]) { Hidden[i] = bHide; A->SetActorHiddenInGame(bHide); }
		Lit += !bHide;
	}
}

int32 ABRZoneDirector::GetZoneState(FName Name) const
{
	for (int32 i = 0; i < Zones.Num() && Streams.IsValidIndex(i); ++i) if (Zones[i].Name == Name && Streams[i])
		return Streams[i]->IsLevelVisible() ? 3 : Streams[i]->IsLevelLoaded() ? 2 : Streams[i]->ShouldBeLoaded() ? 1 : 0;
	return -1;
}

bool ABRZoneDirector::IsReady(FVector Place) const
{
	for (int32 i = 0; i < Zones.Num(); ++i) if ((InAny(Zones[i].Load, Place) || InAny(Zones[i].Solid, Place)) && GetZoneState(Zones[i].Name) != 3) return false;
	return true;
}

FString ABRZoneDirector::Describe() const
{
	static const TCHAR* const Names[] = { TEXT("-"), TEXT("unloaded"), TEXT("LOADING"), TEXT("loaded"), TEXT("VISIBLE") };
	FString T = TEXT("ZONES\n");
	for (const FBRZone& Z : Zones) T += FString::Printf(TEXT("%-22s %s\n"), *Z.Name.ToString(), Names[GetZoneState(Z.Name) + 1]);
	for (const ULevelStreaming* L : GetWorld()->GetStreamingLevels()) if (L && !Streams.Contains(L))
		T += FString::Printf(TEXT("%-22s %s\n"), *UWorld::RemovePIEPrefix(FPackageName::GetShortName(L->GetWorldAssetPackageFName())).Left(28), Names[L->IsLevelVisible() ? 4 : L->IsLevelLoaded() ? 3 : L->ShouldBeLoaded() ? 2 : 1]);
	return T + FString::Printf(TEXT("Lamps considered %d of %d\n"), Lit, Lamps.Num());
}
