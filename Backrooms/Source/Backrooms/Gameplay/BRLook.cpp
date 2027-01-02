#include "BRLook.h"
#include "Components/InputComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"

ABRLookDirector::ABRLookDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	RootComponent = Post;
	Post->bUnbound = true;
	Post->Priority = 50.f; // after the ones of the environment and of the interiors
	NextKey = EKeys::F7;
}

void ABRLookDirector::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// in the editor: only the one chosen by hand
	Post->Settings = Looks.IsValidIndex(Active - 1) ? Looks[Active - 1].Settings : FPostProcessSettings();
	Post->BlendWeight = Looks.IsValidIndex(Active - 1) ? 1.f : 0.f;
}

void ABRLookDirector::BeginPlay()
{
	Super::BeginPlay();
	// one layer for each look, so that two of them can be on the screen during a change
	Post->BlendWeight = 0.f;
	for (int32 i = 0; i < Looks.Num(); ++i)
	{
		UPostProcessComponent* P = NewObject<UPostProcessComponent>(this, NAME_None, RF_Transient);
		P->bUnbound = true; P->Priority = Post->Priority + 0.01f * i; P->Settings = Looks[i].Settings; P->BlendWeight = 0.f; P->bEnabled = false;
		P->SetupAttachment(Post); P->RegisterComponent();
		LookLayers.Add(P);
	}
	Weights.Init(0.f, Looks.Num());
	SetLook(Active);
#if !UE_BUILD_SHIPPING
	if (!bTestKey) return;
	EnableInput(UGameplayStatics::GetPlayerController(this, 0));
	if (InputComponent) InputComponent->BindKey(NextKey, IE_Pressed, this, &ABRLookDirector::NextLook).bConsumeInput = false;
#endif
}

void ABRLookDirector::SetLook(int32 Index)
{
	Active = Looks.IsValidIndex(Index - 1) ? Index : 0;
	for (int32 i = 0; i < Weights.Num(); ++i) Weights[i] = i == Active - 1 ? 1.f : 0.f;
	Apply();
}

void ABRLookDirector::Apply()
{
	for (int32 i = 0; i < LookLayers.Num(); ++i) if (LookLayers[i])
	{
		LookLayers[i]->bEnabled = Weights[i] > 0.001f;
		LookLayers[i]->BlendWeight = FMath::SmoothStep(0.f, 1.f, Weights[i]);
	}
}

bool ABRLookDirector::UnderRoof(const FVector& From) const
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRLook), false, UGameplayStatics::GetPlayerPawn(this, 0));
	static const FVector Dirs[] = { FVector(0, 0, 1), FVector(0.45, 0, 1), FVector(-0.45, 0, 1), FVector(0, 0.45, 1), FVector(0, -0.45, 1) };
	int32 Hits = 0;
	FHitResult H;
	for (const FVector& D : Dirs) if (GetWorld()->LineTraceSingleByChannel(H, From, From + D * 650.f, ECC_Visibility, Q)) ++Hits;
	return Hits >= 4;
}

int32 ABRLookDirector::Wanted() const
{
	if (bInterior && InteriorLook > 0) return InteriorLook;
	const AActor* E = Environment.Get();
	const FObjectPropertyBase* P = E ? FindFProperty<FObjectPropertyBase>(E->GetClass(), TEXT("CurrentPreset")) : nullptr;
	const UObject* Preset = P ? P->GetObjectPropertyValue_InContainer(E) : nullptr;
	if (Preset) for (const TPair<FString, int32>& L : LookOfPreset) if (Preset->GetName().Contains(L.Key)) return L.Value;
	return Active;
}

void ABRLookDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bAutomatic || bByHand || Weights.IsEmpty()) return;
	NextLookAt -= DeltaSeconds;
	if (NextLookAt <= 0.f)
	{
		NextLookAt = 0.2f;
		if (!Environment.IsValid()) for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->GetClass()->GetName().StartsWith(TEXT("BP_EnvironmentController"))) { Environment = *It; break; }
		if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			// two equal answers in a row: passing under something narrow does not start a change
			const bool bNow = UnderRoof(Cam->GetCameraLocation());
			Votes = bNow == bInterior ? 0 : Votes + 1;
			if (Votes >= 2 || !bStarted) { bInterior = bNow; Votes = 0; }
		}
		const int32 Next = Wanted();
		if (!bStarted) { bStarted = true; SetLook(Next); } else Active = Looks.IsValidIndex(Next - 1) ? Next : 0;
	}
	bool bMoved = false;
	const float Step = BlendTime > 0.f ? DeltaSeconds / BlendTime : 1.f;
	for (int32 i = 0; i < Weights.Num(); ++i)
	{
		const float W = FMath::FInterpConstantTo(Weights[i], i == Active - 1 ? 1.f : 0.f, 1.f, Step);
		bMoved |= W != Weights[i]; Weights[i] = W;
	}
	if (bMoved) Apply();
}

void ABRLookDirector::NextLook()
{
	// one step per press, even if the key press is repeated while it is held
	static double Last = 0; const double Now = FPlatformTime::Seconds(); const bool bHeld = Now - Last < 0.15; Last = Now; if (bHeld) return;
	if (bAutomatic && !bByHand) { bByHand = true; SetLook(0); }
	else if (bAutomatic && Active == Looks.Num()) { bByHand = false; bStarted = false; NextLookAt = 0.f; }
	else SetLook((Active + 1) % (Looks.Num() + 1));
	if (GEngine) GEngine->AddOnScreenDebugMessage(uint64(GetUniqueID()), 2.5f, FColor::White, bAutomatic && !bByHand ? FString(TEXT("Look: automatic (place and time of day)")) : FString::Printf(TEXT("Look %d: %s"), Active, *GetLookName()));
}
