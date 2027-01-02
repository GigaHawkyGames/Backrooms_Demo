// Development only: walks a list of camera spots, measures the frame time, takes one picture at each and quits.
// Works in packaged builds, where Python is not available: Backrooms.exe <Map> -BRTour=C:/spots.txt  (each line: name x y z pitch yaw [period])
// Other lines: "!command" runs a console command, "~name speed x y z x y z ..." moves along the points at that speed (cm/s) and lists the slow frames.
// -BRProfile writes the GPU cost of each spot to the log. Columns: frame, game, render, RHI and GPU ms, draw calls, triangles, process RAM and VRAM in MB
#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/MovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "BRInteractiveActors.h"
#include "BRWakeUp.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "RHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "RenderCore.h"
#include "DynamicRHI.h"
#include "HAL/PlatformMemory.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_4.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma comment(lib, "dxgi.lib")
#endif

namespace BRDevTour
{
	struct FSpot { FString Name; FVector Loc = FVector::ZeroVector; FRotator Rot = FRotator::ZeroRotator; int32 Period = -1; float Speed = 0; TArray<FVector> Path; FString Command; };
	static TArray<FSpot> Spots;
	static FString Out, Report;
	static TArray<float> Times;
	static int32 Index = -1;
	static double Phase = 0;
	static bool bShot = false, bProfile = false, bPictures = true;
	static double Sum[4]; static int32 Samples = 0, PathAt = 0;
	static TArray<FString> Slow;

	static int32 VideoMemoryMB()
	{
#if PLATFORM_WINDOWS
		static IDXGIAdapter3* Adapter = nullptr;
		if (!Adapter)
		{
			IDXGIFactory1* Factory = nullptr; IDXGIAdapter1* First = nullptr;
			if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&Factory))) && SUCCEEDED(Factory->EnumAdapters1(0, &First))) First->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&Adapter));
		}
		DXGI_QUERY_VIDEO_MEMORY_INFO I = {};
		if (Adapter && SUCCEEDED(Adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &I))) return int32(I.CurrentUsage >> 20);
#endif
		return 0;
	}

	static void Sample()
	{
		Sum[0] += FPlatformTime::ToMilliseconds(GGameThreadTime); Sum[1] += FPlatformTime::ToMilliseconds(GRenderThreadTime); Sum[2] += FPlatformTime::ToMilliseconds(GRHIThreadTime); Sum[3] += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); ++Samples;
	}

	static void Write(const FString& Name)
	{
		Times.Sort(); const int32 N = Times.Num(); if (!N) return; const double D = FMath::Max(Samples, 1);
		Report += FString::Printf(TEXT("%s median %.1f ms fps %.0f p95 %.1f p99 %.1f max %.1f frames %d | game %.1f render %.1f rhi %.1f gpu %.1f | draws %d tris %.2fM | ram %d vram %d\n"), *Name, Times[N / 2], 1000 / Times[N / 2], Times[int32(N * .95f)], Times[int32(N * .99f)], Times.Last(), N,
			Sum[0] / D, Sum[1] / D, Sum[2] / D, Sum[3] / D, GNumDrawCallsRHI[0], GNumPrimitivesDrawnRHI[0] / 1e6, int32(FPlatformMemory::GetStats().UsedPhysical >> 20), VideoMemoryMB());
		for (const FString& L : Slow) Report += TEXT("    slow ") + L + LINE_TERMINATOR;
		FFileHelper::SaveStringToFile(Report, *(Out / TEXT("tour.txt")));
	}

	static APlayerController* Player()
	{
		for (const FWorldContext& C : GEngine->GetWorldContexts())
			if (C.World() && C.World()->IsGameWorld() && C.World()->HasBegunPlay()) return C.World()->GetFirstPlayerController();
		return nullptr;
	}

	static void Go(APlayerController* PC, const FSpot& S)
	{
		FMemory::Memzero(Sum); Samples = 0; PathAt = 0; Slow.Reset(); Times.Reset();
		if (!S.Command.IsEmpty()) { PC->ConsoleCommand(S.Command); return; }
		if (S.Period >= 0)
			for (TActorIterator<AActor> It(PC->GetWorld()); It; ++It)
				if (UFunction* F = It->GetClass()->FindFunctionByName(TEXT("SelectTestPreset")))
				{
					uint8* Data = static_cast<uint8*>(FMemory_Alloca(FMath::Max<int32>(F->ParmsSize, 16))); FMemory::Memzero(Data, FMath::Max<int32>(F->ParmsSize, 16));
					if (F->ParmsSize >= 4) *reinterpret_cast<int32*>(Data) = S.Period; else if (F->ParmsSize >= 1) *Data = uint8(S.Period);
					It->ProcessEvent(F, Data); break;
				}
		if (APawn* P = PC->GetPawn())
		{
			P->SetActorHiddenInGame(true); P->SetActorEnableCollision(false);
			if (UActorComponent* M = P->FindComponentByClass<UMovementComponent>()) M->SetComponentTickEnabled(false);
			PC->SetControlRotation(S.Rot); P->SetActorLocation(S.Loc - FVector(0, 0, 65));
		}
	}

	static bool Tick(float Dt)
	{
		APlayerController* PC = Player();
		if (!PC || !PC->GetPawn()) return true;
		if (Index < 0) for (TActorIterator<ABRWakeUp> It(PC->GetWorld()); It; ++It) if (It->IsPlaying()) { Phase = 0; return true; } // the scene of waking up owns the camera
		if (Index < 0 && (PC->GetWorld()->GetTimeSeconds() < 30.f || PC->GetViewTarget() != PC->GetPawn())) { Phase = 0; return true; }
		Phase += Dt;
		auto Next = [PC]() { Phase = 0; bShot = false; Times.Reset(); if (++Index >= Spots.Num()) { FPlatformMisc::RequestExit(false); return false; } Go(PC, Spots[Index]); return true; };
		if (Index < 0) { if (Phase > 5) { Index = 0; Phase = 0; Go(PC, Spots[0]); } return true; }
		if (!Spots[Index].Command.IsEmpty()) return Phase > .3 ? Next() : true;
		if (Spots[Index].Path.Num())
		{
			const FSpot& W = Spots[Index]; APawn* P = PC->GetPawn(); if (Phase < 4) return true; // the start of the path settles first
			Times.Add(Dt * 1000); Sample(); const FVector Here = P->GetActorLocation(), To = W.Path[PathAt] - FVector(0, 0, 65), D = To - Here;
			if (Dt > .025f) Slow.Add(FString::Printf(TEXT("%.1f s  %.0f ms  at %.0f %.0f %.0f  game %.0f render %.0f gpu %.0f"), Phase - 4, Dt * 1000, Here.X, Here.Y, Here.Z, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
			const float Step = W.Speed * FMath::Min(Dt, .1f); P->SetActorLocation(D.Size() <= Step ? To : Here + D.GetSafeNormal() * Step);
			if (FVector(D.X, D.Y, 0).Size() > 20) PC->SetControlRotation(FMath::RInterpTo(PC->GetControlRotation(), FRotator(D.Rotation().Pitch, D.Rotation().Yaw, 0), Dt, 4.f));
			if (D.Size() <= Step && ++PathAt >= W.Path.Num()) { Write(W.Name); return Next(); }
			return true;
		}
		const FSpot& S = Spots[Index];
		if (Phase < 1 && PC->PlayerCameraManager) PC->GetPawn()->AddActorWorldOffset(S.Loc - PC->PlayerCameraManager->GetCameraLocation());
		if (Phase > 4 && Phase < 7) { Times.Add(Dt * 1000); Sample(); }
		if (Phase > 7 && !bShot)
		{
			bShot = true; Write(S.Name);
			if (bProfile) { UE_LOG(LogTemp, Display, TEXT("BRTour profile %s"), *S.Name); PC->ConsoleCommand(TEXT("ProfileGPU")); }
			if (bPictures) FScreenshotRequest::RequestScreenshot(Out / S.Name + TEXT(".png"), false, false);
		}
		if (Phase > 8)
		{
			return Next();
		}
		return true;
	}

	static FAutoConsoleCommandWithWorldAndArgs Doors(TEXT("BR.Doors"), TEXT("1 = open every door, 0 = shut them"), FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& A, UWorld* W)
	{
		for (TActorIterator<ABRMover> It(W); It; ++It) if (It->GetClass()->GetName().Contains(TEXT("Door")) && !It->GetClass()->GetName().Contains(TEXT("Cabinet"))) It->SetOpen(!A.Num() || A[0] != TEXT("0"));
	}));

	static FDelayedAutoRegisterHelper Register(EDelayedRegisterRunPhase::EndOfEngineInit, []
	{
		FString File; if (!FParse::Value(FCommandLine::Get(), TEXT("BRTour="), File)) return;
		TArray<FString> Lines; FFileHelper::LoadFileToStringArray(Lines, *File); Out = FPaths::GetPath(File); bProfile = FParse::Param(FCommandLine::Get(), TEXT("BRProfile")); bPictures = !FParse::Param(FCommandLine::Get(), TEXT("BRNoPictures"));
		for (const FString& L : Lines)
		{
			if (L.StartsWith(TEXT("!"))) { Spots.AddDefaulted_GetRef().Command = L.Mid(1); continue; }
			TArray<FString> T; L.ParseIntoArrayWS(T); if (T.Num() < 6) continue;
			if (L.StartsWith(TEXT("~")))
			{
				FSpot& W = Spots.AddDefaulted_GetRef(); W.Name = T[0].Mid(1); W.Speed = FCString::Atof(*T[1]);
				for (int32 I = 2; I + 2 < T.Num(); I += 3) W.Path.Add(FVector(FCString::Atod(*T[I]), FCString::Atod(*T[I + 1]), FCString::Atod(*T[I + 2])));
				W.Loc = W.Path[0]; if (W.Path.Num() > 1) W.Rot = FRotator(0, (W.Path[1] - W.Path[0]).Rotation().Yaw, 0); continue;
			}
			FSpot& S = Spots.AddDefaulted_GetRef(); S.Name = T[0]; S.Loc = FVector(FCString::Atod(*T[1]), FCString::Atod(*T[2]), FCString::Atod(*T[3])); S.Rot = FRotator(FCString::Atod(*T[4]), FCString::Atod(*T[5]), 0);
			if (T.Num() > 6) S.Period = FCString::Atoi(*T[6]);
		}
		if (Spots.Num()) FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
	});
}
#endif
