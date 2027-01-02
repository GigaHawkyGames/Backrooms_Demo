#include "BRFootage.h"
#include "BRCamcorder.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Async/Async.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SphereComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Kismet/GameplayStatics.h"
#include "ImageUtils.h"
#include "Misc/Guid.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PostProcess/PostProcessMaterialInputs.h"
#include "RenderGraphUtils.h"
#include "RHIGPUReadback.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "ScreenPass.h"
#include "TextureResource.h"

#define LOCTEXT_NAMESPACE "Backrooms"

static constexpr float GFilmRate = 30.f, GLongest = 120.f;
static constexpr int32 GMostOwn = 24;
/** On the disk, and what always stays free there */
static constexpr int64 GMostBytes = 6ll << 30, GFreeBytes = 4ll << 30, GFileBytes = 96ll << 20;
static constexpr int32 GQuality = 93;

// ================================================================ Temporary files
FString FBRFilmFile::Folder() { return FPaths::ProjectSavedDir() / TEXT("CamcorderTemp"); }

FBRFilmFile::FBRFilmFile()
{
	IPlatformFile& P = FPlatformFileManager::Get().GetPlatformFile();
	P.CreateDirectoryTree(*Folder());
	Path = Folder() / FGuid::NewGuid().ToString() + TEXT(".film");
	uint64 Total = 0, Free = 0;
	if (FPlatformMisc::GetDiskTotalAndFreeSpace(Folder(), Total, Free) && int64(Free) < GFreeBytes) { UE_LOG(LogBRGameplay, Warning, TEXT("Camcorder: little free space, images are not kept")); return; }
	Out.Reset(P.OpenWrite(*Path, false, true));
}

FBRFilmFile::~FBRFilmFile()
{
	In.Reset(); Out.Reset();
	FPlatformFileManager::Get().GetPlatformFile().DeleteFile(*Path);
}

int64 FBRFilmFile::Add(const TArray64<uint8>& Data)
{
	FScopeLock L(&Lock);
	const int64 At = Size;
	if (!Out || !Out->Write(Data.GetData(), Data.Num())) return -1;
	Size += Data.Num();
	return At;
}

bool FBRFilmFile::Read(int64 At, int64 Num, TArray64<uint8>& Data)
{
	FScopeLock L(&Lock);
	// the reader only knows the size that the file had when it was opened
	if (!In || At + Num > Known) { Known = Size; In.Reset(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path, true)); }
	Data.SetNumUninitialized(Num);
	return In && In->Seek(At) && In->Read(Data.GetData(), Num);
}

// ================================================================ From the graphics card to compressed images
/** Render thread and workers put images in, the game takes them out */
class FBRFilmQueue : public TSharedFromThis<FBRFilmQueue, ESPMode::ThreadSafe>
{
public:
	struct FImage { double Time = 0.0; TSharedPtr<FBRFilmFile, ESPMode::ThreadSafe> File; int64 At = 0, Size = 0; };

	/** Asks for a copy of the picture, reduced only if it is larger than the largest size. Nobody waits for it: it is read some frames later */
	void Copy(FRDGBuilder& Graph, const FScreenPassViewInfo& Info, FScreenPassTexture From, double Time)
	{
		if (!From.IsValid() || Waiting.Num() >= 8) return;
		// always 16:9, the middle of wider or taller windows
		FIntRect& R = From.ViewRect;
		const int32 W = FMath::Min(R.Width(), R.Height() * 16 / 9), H = FMath::Min(R.Height(), R.Width() * 9 / 16);
		R.Min += FIntPoint((R.Width() - W) / 2, (R.Height() - H) / 2); R.Max = R.Min + FIntPoint(W, H);
		const auto Reduce = [&](FIntPoint Size, const TCHAR* Name)
		{
			const FRDGTextureDesc D = FRDGTextureDesc::Create2D(Size, PF_B8G8R8A8, FClearValueBinding::None, ETextureCreateFlags::RenderTargetable | ETextureCreateFlags::ShaderResource | (From.Texture->Desc.Flags & ETextureCreateFlags::SRGB));
			FScreenPassTexture Out(Graph.CreateTexture(D, Name), FIntRect(FIntPoint::ZeroValue, Size));
			AddDrawTexturePass(Graph, Info, From, FScreenPassRenderTarget(Out, ERenderTargetLoadAction::ENoAction));
			From = Out;
		};
		FIntPoint Size(W / 2 * 2, H / 2 * 2);
		if (H > UBRFootageSubsystem::MaxHeight) Size = FIntPoint(UBRFootageSubsystem::MaxWidth, UBRFootageSubsystem::MaxHeight);
		Reduce(Size, TEXT("BRFilm"));
		FWaiting& N = Waiting.AddDefaulted_GetRef();
		N.Time = Time; N.Size = Size; N.Back = MakeUnique<FRHIGPUTextureReadback>(TEXT("BRFilm"));
		AddEnqueueCopyPass(Graph, N.Back.Get(), From.Texture);
	}

	void Poll()
	{
		while (Waiting.Num() && Waiting[0].Back->IsReady())
		{
			const int32 W = Waiting[0].Size.X, H = Waiting[0].Size.Y;
			int32 Pitch = 0;
			TArray64<uint8> Raw;
			{ FScopeLock L(&Lock); if (Spare.Num()) Raw = Spare.Pop(); }
			bool bGood = false;
			if (const uint8* Src = static_cast<const uint8*>(Waiting[0].Back->Lock(Pitch)))
			{
				bGood = true;
				Raw.SetNumUninitialized(int64(W) * H * 4, EAllowShrinking::No);
				for (int32 y = 0; y < H; ++y) FMemory::Memcpy(Raw.GetData() + int64(y) * W * 4, Src + int64(y) * Pitch * 4, W * 4);
			}
			Waiting[0].Back->Unlock();
			const double Time = Waiting[0].Time;
			Waiting.RemoveAt(0);
			if (!bGood) continue;
			AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [Self = AsShared(), Raw = MoveTemp(Raw), Time, W, H]() mutable
			{
				const TSharedPtr<IImageWrapper> J = FModuleManager::GetModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper")).CreateImageWrapper(EImageFormat::JPEG);
				if (!J || !J->SetRaw(Raw.GetData(), Raw.Num(), W, H, ERGBFormat::BGRA, 8)) return;
				const TArray64<uint8> Data = J->GetCompressed(GQuality);
				FImage I; I.Time = Time; I.Size = Data.Num();
				{
					FScopeLock L(&Self->Lock);
					if (Self->Spare.Num() < 4) Self->Spare.Add(MoveTemp(Raw));
					if (!Self->File || Self->File->GetSize() > GFileBytes) Self->File = MakeShared<FBRFilmFile, ESPMode::ThreadSafe>();
					I.File = Self->File;
				}
				if ((I.At = I.File->Add(Data)) < 0) return;
				FScopeLock L(&Self->Lock); Self->Done.Add(MoveTemp(I));
			});
		}
	}
	void Clear() { Waiting.Reset(); }
	/** Nothing is being recorded: the next recording begins another file, and this one goes away with what uses it */
	void EndFile() { FScopeLock L(&Lock); File.Reset(); Spare.Reset(); }
	TArray<FImage> Take() { FScopeLock L(&Lock); return MoveTemp(Done); }

private:
	struct FWaiting { double Time = 0.0; FIntPoint Size; TUniquePtr<FRHIGPUTextureReadback> Back; };
	TArray<FWaiting> Waiting; // render thread only
	FCriticalSection Lock;
	TArray<FImage> Done;
	TArray<TArray64<uint8>> Spare;
	TSharedPtr<FBRFilmFile, ESPMode::ThreadSafe> File;
};

/** Takes the image of the player when it is finished, before the letters are drawn over it */
class FBRFilmView : public FSceneViewExtensionBase
{
public:
	FBRFilmView(const FAutoRegister& R, TSharedRef<FBRFilmQueue, ESPMode::ThreadSafe> In) : FSceneViewExtensionBase(R), Queue(In) {}
	/** Render thread: moment of the image wanted, below 0 = none */
	double Wanted = -1.0;
	virtual void SetupViewFamily(FSceneViewFamily&) override {}
	virtual void SetupView(FSceneViewFamily&, FSceneView&) override {}
	virtual void BeginRenderViewFamily(FSceneViewFamily&) override {}
	virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& V, FPostProcessingPassDelegateArray& Out, bool) override
	{
		if (Pass == EPostProcessingPass::VisualizeDepthOfField && Wanted >= 0.0 && !V.bIsSceneCapture)
			Out.Add(FPostProcessingPassDelegate::CreateRaw(this, &FBRFilmView::Take));
	}
	FScreenPassTexture Take(FRDGBuilder& Graph, const FSceneView& V, const FPostProcessMaterialInputs& In)
	{
		const FScreenPassTexture Same = In.ReturnUntouchedSceneColorForPostProcessing(Graph);
		if (Wanted >= 0.0)
		{
			const FScreenPassTexture Colour = FScreenPassTexture::CopyFromSlice(Graph, In.GetInput(EPostProcessMaterialInput::SceneColor));
			Queue->Copy(Graph, FScreenPassViewInfo(V), Colour, Wanted);
			Wanted = -1.0;
		}
		return Same;
	}
	TSharedRef<FBRFilmQueue, ESPMode::ThreadSafe> Queue;
};

// ================================================================ The thing to film
ABRFilmPoint::ABRFilmPoint()
{
	RootComponent = Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sphere->SetGenerateOverlapEvents(false);
	Sphere->SetCanEverAffectNavigation(false);
	Sphere->ShapeColor = FColor(220, 40, 30);
}

void ABRFilmPoint::OnConstruction(const FTransform& T) { Super::OnConstruction(T); Sphere->SetSphereRadius(Radius, false); }

bool ABRFilmPoint::IsInPicture(const FTransform& Eye, FVector2D Half, float Zoom, const AActor* Player) const
{
	const FVector P = GetActorLocation(), L = Eye.InverseTransformPositionNoScale(P);
	if (L.X < 1.f || L.Size() > MaxDistance * FMath::Max(Zoom, 1.f)) return false;
	if (FMath::Abs(L.Y / L.X) > Half.X * Frame || FMath::Abs(L.Z / L.X) > Half.Y * Frame) return false;
	// enough that one part of it is seen
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRFilm), true, Player);
	const FVector R = Eye.GetRotation().GetRightVector() * Radius * 0.6f, U = Eye.GetRotation().GetUpVector() * Radius * 0.6f;
	for (const FVector& O : { FVector::ZeroVector, U, R, -R, -U })
	{
		FHitResult H;
		if (!GetWorld()->LineTraceSingleByChannel(H, Eye.GetLocation(), P + O, ECC_Visibility, Q)) return true;
		if (FVector::DistSquared(H.ImpactPoint, P) <= FMath::Square(Radius * 1.15f) || (GetAttachParentActor() && H.GetActor() == GetAttachParentActor())) return true;
	}
	return false;
}

// ================================================================ Recordings
UBRFootageSubsystem* UBRFootageSubsystem::Get(const UObject* Context)
{
	const UWorld* W = Context ? Context->GetWorld() : nullptr;
	return W && W->GetGameInstance() ? W->GetGameInstance()->GetSubsystem<UBRFootageSubsystem>() : nullptr;
}

void UBRFootageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper")); // afterwards it is used from other threads
	Queue = MakeShared<FBRFilmQueue, ESPMode::ThreadSafe>();
	// left behind by a game that did not close well. Files in use by another one cannot be deleted
	TArray<FString> Old; IFileManager::Get().FindFiles(Old, *(FBRFilmFile::Folder() / TEXT("*.film")), true, false);
	for (const FString& F : Old) IFileManager::Get().Delete(*(FBRFilmFile::Folder() / F), false, false, true);
}

void UBRFootageSubsystem::Deinitialize()
{
	if (Queue)
	{
		ENQUEUE_RENDER_COMMAND(BRFilmEnd)([Q = Queue, V = View](FRHICommandListImmediate&) { Q->Clear(); });
	}
	View.Reset(); Queue.Reset();
	Close(); Tape.Reset(); Moment.Reset(); Last.Reset(); Receiving.Reset(); Own.Reset(); Filmed.Reset();
	Super::Deinitialize();
}

void UBRFootageSubsystem::RegisterList(const UBRFilmList* List)
{
	if (List) for (const FBRFilmEntry& E : List->Moments)
		if (!E.Id.IsNone() && !Moments.ContainsByPredicate([&E](const FBRFilmEntry& O) { return O.Id == E.Id; })) Moments.Add(E);
}

FBRClipPtr UBRFootageSubsystem::NewClip(FName Id) const
{
	FBRClipPtr C = MakeShared<FBRClip>();
	C->Id = Id; C->From = Clock;
	const UBRNarrativeSubsystem* N = GetGameInstance()->GetSubsystem<UBRNarrativeSubsystem>();
	C->Stamp = N ? N->GetPhoneTime() : FDateTime(2012, 10, 7);
	return C;
}

void UBRFootageSubsystem::CloseClip(FBRClipPtr& Clip, bool bKeep)
{
	if (!Clip) return;
	Clip->To = Clock; Clip->Length = float(Clip->To - Clip->From);
	if (!bKeep || Clip->Length < 0.4f) Receiving.Remove(Clip);
	else if (Clip->Id.IsNone())
	{
		Clip->Number = ++Counter;
		Clip->Title = FText::Format(LOCTEXT("ClipName", "Recording {0}"), FText::AsNumber(Counter));
		Own.Insert(Clip, 0);
		Last = Clip;
		Trim();
	}
	Clip.Reset();
}

void UBRFootageSubsystem::Trim()
{
	int64 Sum = 0;
	for (int32 i = 0; i < Own.Num(); ++i)
	{
		Sum += Own[i]->Bytes();
		if (i > 0 && (i >= GMostOwn || Sum > GMostBytes)) { Own.SetNum(i); break; } // the oldest ones make room
	}
}

float UBRFootageSubsystem::GetProgress() const { return Target.IsValid() ? FMath::Clamp(Progress / FMath::Max(Needed, 0.1f), 0.f, 1.f) : -1.f; }

void UBRFootageSubsystem::PressRecord(ABRPlayerSystems* S)
{
	UBRCamcorderComponent* Cam = S->Camcorder;
	if (!Tape)
	{
		// if a key moment is already being recorded by itself, from now on it is also a recording of the player, from its beginning
		Tape = NewClip(NAME_None);
		if (bAuto && Moment) { Tape->From = Moment->From; Tape->Frames = Moment->Frames; }
		Receiving.Add(Tape);
		bAuto = false;
		Cam->SetRecording(true);
	}
	else
	{
		CloseClip(Tape, true);
		if (Moment) bAuto = true; else Cam->SetRecording(false);
	}
}

void UBRFootageSubsystem::Finish(ABRPlayerSystems* S)
{
	CloseClip(Tape, true); CloseClip(Moment, false);
	Target.Reset(); bAuto = false;
	S->Camcorder->SetRecording(false);
}

void UBRFootageSubsystem::HandleReset(const UObject* Context)
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(Context);
	CloseClip(Moment, false); Target.Reset(); bAuto = false; SinceDone = SinceStart = 100.f;
	Close();
	for (auto It = Filmed.CreateIterator(); It; ++It) if (!N || N->GetFlag(FilmFlag(It.Key())) == 0) It.RemoveCurrent();
	if (!N || N->GetFlag(UBRNarrativeSubsystem::ItemFlag(TEXT("Camcorder"))) == 0) { Own.Reset(); Tape.Reset(); Receiving.Reset(); Last.Reset(); Counter = 0; }
}

void UBRFootageSubsystem::Update(ABRPlayerSystems* S, float Dt)
{
	UBRCamcorderComponent* Cam = S->Camcorder;
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S);
	const APlayerController* PC = UGameplayStatics::GetPlayerController(S, 0);
	if (!N || !PC || !PC->PlayerCameraManager || !Queue) return;
	Clock += Dt; SinceDone += Dt; SinceStart += Dt;

	// --- key moments
	const bool bLooking = S->IsViewfinder() && Cam->IsFirstPerson();
	const FTransform Eye(PC->PlayerCameraManager->GetCameraRotation(), PC->PlayerCameraManager->GetCameraLocation());
	const float Tan = FMath::Tan(FMath::DegreesToRadians(Cam->GetDrawnFOV() * 0.5f));
	const FVector2D Half(Tan, FMath::Tan(FMath::DegreesToRadians(Cam->GetPictureFOV() * 0.5f)) * 9.f / 16.f);
	const auto Good = [&](const ABRFilmPoint* P) { return P->bEnabled && !P->Id.IsNone() && N->GetFlag(FilmFlag(P->Id)) == 0 && N->CheckConditions(P->Conditions) && P->IsInPicture(Eye, Half, Cam->GetZoom(), S->GetBoundPawn()); };
	if (!Target.IsValid())
	{
		if (Moment) { CloseClip(Moment, false); if (bAuto) { bAuto = false; Cam->SetRecording(false); } } // it disappeared
		if (bLooking) for (TActorIterator<ABRFilmPoint> It(S->GetWorld()); It; ++It) if (Good(*It))
		{
			Target = *It; Progress = Lost = 0.f; SinceStart = 0.f; SinceDone = 100.f;
			const FBRFilmEntry* E = Moments.FindByPredicate([&It](const FBRFilmEntry& O) { return O.Id == It->Id; });
			if (!E) { UE_LOG(LogBRGameplay, Warning, TEXT("Film point %s: the Id %s is not in the list of the map"), *It->GetName(), *It->Id.ToString()); FBRFilmEntry New; New.Id = It->Id; Moments.Add(New); E = &Moments.Last(); }
			Needed = E->Seconds;
			Moment = NewClip(It->Id); Moment->Title = E->Title;
			Receiving.Add(Moment);
			if (!Cam->IsRecording()) { bAuto = true; Cam->SetRecording(true); }
			N->RaiseEvent(FName(*(TEXT("Film.") + It->Id.ToString() + TEXT(".Start"))));
			break;
		}
	}
	else
	{
		ABRFilmPoint* P = Target.Get();
		if (bLooking && Good(P)) { Progress += Dt; Lost = 0.f; } else Lost += Dt;
		if (Progress >= Needed)
		{
			const FName Id = P->Id;
			Filmed.Add(Id, Moment); Last = Moment;
			CloseClip(Moment, true);
			Target.Reset(); SinceDone = 0.f;
			if (bAuto) { bAuto = false; Cam->SetRecording(false); }
			N->SetFlag(FilmFlag(Id), 1); N->ApplyFlags(P->SetFlags);
			N->RaiseEvent(FName(*(TEXT("Film.") + Id.ToString() + TEXT(".Done")))); N->RaiseEvent(P->RaiseEvent);
		}
		else if (Lost > (bLooking ? 2.5f : 0.6f))
		{
			CloseClip(Moment, false); Target.Reset();
			if (bAuto) { bAuto = false; Cam->SetRecording(false); }
		}
	}
	if (Tape && (!Cam->IsRecording() || Clock - Tape->From > GLongest)) { CloseClip(Tape, true); if (Moment) bAuto = true; else if (Cam->IsRecording()) Cam->SetRecording(false); }

	// --- images
	const bool bWant = Tape || Moment;
	if (bWant && Clock >= NextGrab)
	{
		NextGrab = FMath::Max(NextGrab + 1.0 / GFilmRate, Clock - 0.5 / GFilmRate); // keeps the pace when the game does not run at a multiple of it
		if (Cam->IsFullscreen())
		{
			if (!View) View = FSceneViewExtensions::NewExtension<FBRFilmView>(Queue.ToSharedRef());
			ENQUEUE_RENDER_COMMAND(BRFilmWant)([V = View, T = Clock](FRHICommandListImmediate&) { V->Wanted = T; });
		}
		else if (UTextureRenderTarget2D* Small = Cam->IsStowed() ? nullptr : Cam->GetPicture())
		{
			// carried low: what its small screen shows
			ENQUEUE_RENDER_COMMAND(BRFilmSmall)([Q = Queue, R = Small->GameThread_GetRenderTargetResource(), T = Clock](FRHICommandListImmediate& Cmd)
			{
				if (!R || !R->GetRenderTargetTexture()) return;
				FRDGBuilder Graph(Cmd);
				FRDGTextureRef Tex = Graph.RegisterExternalTexture(CreateRenderTarget(R->GetRenderTargetTexture(), TEXT("BRFilmSmall")));
				Q->Copy(Graph, FScreenPassViewInfo(), FScreenPassTexture(Tex), T);
				Graph.Execute();
			});
		}
	}
	if (Receiving.Num())
	{
		ENQUEUE_RENDER_COMMAND(BRFilmPoll)([Q = Queue](FRHICommandListImmediate&) { Q->Poll(); });
	}
	Collect();

	// --- playing
	if (Playing)
	{
		if (bPlaying) PlayTime += Dt;
		if (PlayTime >= Playing->Length) { PlayTime = Playing->Length; bPlaying = false; }
		int32 Now = 0;
		while (Now + 1 < Playing->Frames.Num() && Playing->Frames[Now + 1].Time <= PlayTime) ++Now;
		if (Now != Shown && Asked < 0 && Playing->Frames.IsValidIndex(Now)) { Asked = Now; Decode(Playing, Now, false); }
	}
}

void UBRFootageSubsystem::Collect()
{
	for (FBRFilmQueue::FImage& I : Queue->Take())
	{
		for (const FBRClipPtr& C : Receiving)
		{
			if (I.Time < C->From || I.Time > C->To) continue;
			const float T = float(I.Time - C->From);
			int32 At = C->Frames.Num(); // the workers do not finish in order
			while (At > 0 && C->Frames[At - 1].Time > T) --At;
			C->Frames.Insert(FBRClipFrame{ T, I.File, I.At, I.Size }, At);
		}
	}
	if (Receiving.RemoveAll([this](const FBRClipPtr& C) { return Clock > C->To + 1.5; }) && Receiving.IsEmpty()) Queue->EndFile();
}

// ================================================================ Playing
UTexture2D* UBRFootageSubsystem::MakeTexture(FIntPoint Size)
{
	UTexture2D* T = UTexture2D::CreateTransient(Size.X, Size.Y, PF_B8G8R8A8);
	T->SRGB = true; T->NeverStream = true; T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp;
	T->UpdateResource();
	return T;
}

void UBRFootageSubsystem::Upload(UTexture2D* T, TArray64<uint8>&& Pixels)
{
	TArray64<uint8>* Keep = new TArray64<uint8>(MoveTemp(Pixels));
	const int32 W = T->GetSizeX(), H = T->GetSizeY();
	FUpdateTextureRegion2D* R = new FUpdateTextureRegion2D(0, 0, 0, 0, W, H);
	T->UpdateTextureRegions(0, 1, R, W * 4, 4, Keep->GetData(), [Keep](uint8*, const FUpdateTextureRegion2D* Region) { delete Keep; delete Region; });
}

void UBRFootageSubsystem::Decode(const FBRClipPtr& Clip, int32 Frame, bool bStill)
{
	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [Self = TWeakObjectPtr<UBRFootageSubsystem>(this), Weak = TWeakPtr<FBRClip>(Clip), F = Clip->Frames[Frame], Frame, bStill]
	{
		FDecoded D; D.Clip = Weak; D.Frame = Frame; D.bStill = bStill;
		const TSharedPtr<IImageWrapper> J = FModuleManager::GetModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper")).CreateImageWrapper(EImageFormat::JPEG);
		TArray64<uint8> Data;
		if (!J || !F.File->Read(F.At, F.Size, Data) || !J->SetCompressed(Data.GetData(), Data.Num()) || !J->GetRaw(ERGBFormat::BGRA, 8, D.Pixels)) D.Pixels.Reset();
		else
		{
			D.Size = FIntPoint(J->GetWidth(), J->GetHeight());
			if (bStill)
			{
				const FIntPoint Z(StillWidth, StillHeight);
				TArray64<uint8> Less; Less.SetNumUninitialized(int64(Z.X) * Z.Y * 4);
				FImageUtils::ImageResize(D.Size.X, D.Size.Y, TArrayView<const FColor>(reinterpret_cast<const FColor*>(D.Pixels.GetData()), D.Size.X * D.Size.Y), Z.X, Z.Y, TArrayView<FColor>(reinterpret_cast<FColor*>(Less.GetData()), Z.X * Z.Y), false);
				D.Size = Z; D.Pixels = MoveTemp(Less);
			}
		}
		AsyncTask(ENamedThreads::GameThread, [Self, D = MoveTemp(D)]() mutable
		{
			UBRFootageSubsystem* Me = Self.Get();
			const FBRClipPtr C = D.Clip.Pin();
			if (!Me) return;
			if (!D.bStill) Me->Asked = -1;
			if (!C || D.Pixels.IsEmpty()) return;
			if (D.bStill)
			{
				const int32 i = Me->StillOf.IndexOfByPredicate([&C](const TWeakPtr<FBRClip>& W) { return W.Pin() == C; });
				if (Me->Stills.IsValidIndex(i) && !Me->Stills[i]) { Me->Stills[i] = MakeTexture(D.Size); Upload(Me->Stills[i], MoveTemp(D.Pixels)); }
			}
			else if (C == Me->Playing)
			{
				if (!Me->Screen || Me->Screen->GetSizeX() != D.Size.X || Me->Screen->GetSizeY() != D.Size.Y) Me->Screen = MakeTexture(D.Size);
				Upload(Me->Screen, MoveTemp(D.Pixels));
				Me->Shown = D.Frame; Me->bScreenReady = true;
			}
		});
	});
}

UTexture2D* UBRFootageSubsystem::GetStill(const FBRClipPtr& Clip)
{
	if (!Clip || Clip->Frames.IsEmpty()) return nullptr;
	const int32 i = StillOf.IndexOfByPredicate([&Clip](const TWeakPtr<FBRClip>& W) { return W.Pin() == Clip; });
	if (i != INDEX_NONE) return Stills[i];
	for (int32 k = StillOf.Num() - 1; k >= 0; --k) if (!StillOf[k].IsValid()) { StillOf.RemoveAt(k); Stills.RemoveAt(k); }
	StillOf.Add(Clip); Stills.Add(nullptr);
	Decode(Clip, FMath::Min(Clip->Frames.Num() - 1, Clip->Frames.Num() / 2), true);
	return nullptr;
}

void UBRFootageSubsystem::Open(const FBRClipPtr& Clip) { Playing = Clip; PlayTime = 0.f; Shown = -1; bPlaying = false; bScreenReady = false; if (Clip) Clip->bNew = false; }
void UBRFootageSubsystem::Close() { Playing.Reset(); bPlaying = false; bScreenReady = false; }
void UBRFootageSubsystem::SetPlaying(bool b)
{
	if (b && Playing && PlayTime >= Playing->Length - 0.02f) PlayTime = 0.f;
	bPlaying = b && Playing.IsValid();
}

int32 UBRFootageSubsystem::CountFrames(FName Id, int32 i) const { const FBRClipPtr C = Id.IsNone() ? (Own.IsValidIndex(i) ? Own[i] : nullptr) : Filmed.FindRef(Id); return C ? C->Frames.Num() : -1; }
float UBRFootageSubsystem::GetClipLength(FName Id, int32 i) const { const FBRClipPtr C = Id.IsNone() ? (Own.IsValidIndex(i) ? Own[i] : nullptr) : Filmed.FindRef(Id); return C ? C->Length : -1.f; }
float UBRFootageSubsystem::GetMegabytes() const { int64 B = 0; for (const FBRClipPtr& C : Own) B += C->Bytes(); for (const auto& P : Filmed) B += P.Value->Bytes(); return B / 1048576.f; }

bool UBRFootageSubsystem::ExportFrame(FName Id, int32 i, float Seconds, const FString& Path) const
{
	const FBRClipPtr C = Id.IsNone() ? (Own.IsValidIndex(i) ? Own[i] : nullptr) : Filmed.FindRef(Id);
	if (!C || C->Frames.IsEmpty()) return false;
	const FBRClipFrame* Best = &C->Frames[0];
	for (const FBRClipFrame& F : C->Frames) if (FMath::Abs(F.Time - Seconds) < FMath::Abs(Best->Time - Seconds)) Best = &F;
	TArray64<uint8> Data;
	return Best->File->Read(Best->At, Best->Size, Data) && FFileHelper::SaveArrayToFile(Data, *Path);
}

#undef LOCTEXT_NAMESPACE
