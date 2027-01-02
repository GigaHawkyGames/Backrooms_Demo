#include "BRPlayerSystems.h"
#include "BRCamcorder.h"
#include "BRCameraFeel.h"
#include "BRMicrophone.h"
#include "BRLocomotion.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "BRCapsuleView.h"
#include "BRChapter.h"
#include "BRHands.h"
#include "BRHome.h"
#include "BackroomsCharacter.h"
#include "BRDebugPanel.h"
#include "BRDialogueComponent.h"
#include "BREvents.h"
#include "BRFootage.h"
#include "BRFootageMenu.h"
#include "BRHud.h"
#include "BRInteractiveActors.h"
#include "BRNarrativeSubsystem.h"
#include "BRPhoneScreen.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Slate/WidgetRenderer.h"

#define LOCTEXT_NAMESPACE "Backrooms"

const FName ABRPlayerSystems::ClothesFlag(TEXT("Player.Clothes"));

ABRPlayerSystems::ABRPlayerSystems()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // the camera of this frame is already final
	RootComponent = ViewRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ViewRoot"));
	Dialogue = CreateDefaultSubobject<UBRDialogueComponent>(TEXT("Dialogue"));
	InspectPivot = CreateDefaultSubobject<USceneComponent>(TEXT("InspectPivot"));
	InspectPivot->SetupAttachment(ViewRoot);
	InspectOffset = CreateDefaultSubobject<USceneComponent>(TEXT("InspectOffset"));
	InspectOffset->SetupAttachment(InspectPivot);
	const auto MakeView = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(ViewRoot);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		return C;
	};
	PhoneView = MakeView(TEXT("PhoneView"));
	Hands = CreateDefaultSubobject<UBRHandsComponent>(TEXT("Hands"));
	Hands->SetupAttachment(ViewRoot);
	Camcorder = CreateDefaultSubobject<UBRCamcorderComponent>(TEXT("Camcorder"));
	Camcorder->SetupAttachment(ViewRoot);
	Microphone = CreateDefaultSubobject<UBRMicrophoneComponent>(TEXT("Microphone"));
	Capsule = CreateDefaultSubobject<UBRCapsuleView>(TEXT("CapsuleView"));
	Capsule->SetupAttachment(ViewRoot);
	InspectLamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("InspectLamp"));
	InspectLamp->SetupAttachment(ViewRoot);
	InspectLamp->SetIntensityUnits(ELightUnits::Candelas);
	InspectLamp->SetAttenuationRadius(70.f);
	InspectLamp->SetCastShadows(false);
	InspectLamp->SetVisibility(false);
	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	Post->SetupAttachment(ViewRoot);
	Post->bUnbound = true;
	Post->Priority = 50.f;
	Post->bEnabled = false;
	FootstepSettings = CreateDefaultSubobject<UBRFootstepComponent>(TEXT("FootstepSettings")); // only holds the values
	FootstepSettings->PrimaryComponentTick.bStartWithTickEnabled = false;
}

ABRPlayerSystems* ABRPlayerSystems::Get(const UObject* Context)
{
	UWorld* World = Context ? Context->GetWorld() : nullptr;
	if (!World) return nullptr;
	for (TActorIterator<ABRPlayerSystems> It(World); It; ++It) return *It;
	return nullptr;
}

void ABRPlayerSystems::BeginPlay()
{
	Super::BeginPlay();
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this))
	{
		N->OnObjectiveChanged.AddDynamic(this, &ABRPlayerSystems::HandleObjective);
		N->OnMessageReceived.AddDynamic(this, &ABRPlayerSystems::HandleMessage);
		N->OnStateReset.AddDynamic(this, &ABRPlayerSystems::HandleReset);
		N->OnStateRestored.AddDynamic(this, &ABRPlayerSystems::HandleRestored);
		N->RegisterPhone(PhoneData);
		N->RegisterObjectives(Objectives);
	}
	if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this)) F->RegisterList(FilmList);
	PhoneView->SetStaticMesh(PhoneMesh);
	Camcorder->Setup(this);
	if (!IsRunningCommandlet() && FSlateApplication::IsInitialized() && GEngine->GameViewport)
	{
		Hud = SNew(SBRHud).Systems(this);
		GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(), 5);
		PhoneScreen = SNew(SBRPhoneScreen).Systems(this);
		FootageMenu = SNew(SBRFootageMenu).Systems(this);
		PhoneRenderer = MakeShared<FWidgetRenderer>(true);
		PhoneTarget = NewObject<UTextureRenderTarget2D>(this);
		PhoneTarget->ClearColor = FLinearColor::Black;
		PhoneTarget->InitCustomFormat(480, 640, PF_B8G8R8A8, false);
		if (PhoneScreenMaterial)
		{
			const int32 Slot = PhoneView->GetMaterialIndex(PhoneScreenSlot);
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(PhoneScreenMaterial, this);
			M->SetTextureParameterValue(TEXT("Screen"), PhoneTarget);
			PhoneView->SetMaterial(FMath::Max(Slot, 0), M);
		}
	}
}

void ABRPlayerSystems::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GEngine && GEngine->GameViewport)
	{
		if (Hud) GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
		if (DebugPanel) GEngine->GameViewport->RemoveViewportWidgetContent(DebugPanel.ToSharedRef());
	}
	Hud.Reset(); DebugPanel.Reset(); PhoneScreen.Reset(); FootageMenu.Reset(); PhoneRenderer.Reset();
	if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this)) { F->Finish(this); F->Close(); }
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->OnObjectiveChanged.RemoveAll(this); N->OnMessageReceived.RemoveAll(this); N->OnStateReset.RemoveAll(this); N->OnStateRestored.RemoveAll(this); }
	Super::EndPlay(Reason);
}

/** Runs once for each pawn the player possesses. The character itself is not modified. */
void ABRPlayerSystems::BindPlayer(APawn* Pawn)
{
	APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (!PC || !PC->IsLocalController()) return;
	const bool bFirst = !BoundPawn.IsValid();
	BoundPawn = Pawn;
	bPawnBlocked = false;
	if (bFirst)
	{
		if (UEnhancedInputLocalPlayerSubsystem* S = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (Mapping) S->AddMappingContext(Mapping, 5);
		}
		EnableInput(PC);
		if (UEnhancedInputComponent* E = Cast<UEnhancedInputComponent>(InputComponent))
		{
			const auto Bind = [E, this](const UInputAction* A, void (ABRPlayerSystems::*F)()) { if (A) E->BindAction(A, ETriggerEvent::Started, this, F); };
			Bind(InteractAction, &ABRPlayerSystems::PressPrimary);
			Bind(SecondaryAction, &ABRPlayerSystems::PressSecondary);
			Bind(BackAction, &ABRPlayerSystems::PressBack);
			Bind(PhoneAction, &ABRPlayerSystems::PressPhone);
			Bind(CamcorderAction, &ABRPlayerSystems::PressCamcorder);
			Bind(ViewfinderAction, &ABRPlayerSystems::PressViewfinder);
			Bind(RecordAction, &ABRPlayerSystems::PressRecord);
			Bind(ObjectivesAction, &ABRPlayerSystems::PressObjectives);
			Bind(DebugAction, &ABRPlayerSystems::PressDebug);
			Bind(MapAction, &ABRPlayerSystems::PressMap);
			Bind(NightAction, &ABRPlayerSystems::PressNight);
			Bind(FootageAction, &ABRPlayerSystems::PressFootage);
			Bind(MicrophoneAction, &ABRPlayerSystems::PressMicrophone);
			const auto Hold = [E, this](const UInputAction* A, void (ABRPlayerSystems::*Down)(), void (ABRPlayerSystems::*Up)())
			{
				if (!A) return;
				E->BindAction(A, ETriggerEvent::Started, this, Down);
				E->BindAction(A, ETriggerEvent::Completed, this, Up); E->BindAction(A, ETriggerEvent::Canceled, this, Up);
			};
			Hold(LeanLeftAction, &ABRPlayerSystems::PressLeanLeft, &ABRPlayerSystems::ReleaseLeanLeft);
			Hold(LeanRightAction, &ABRPlayerSystems::PressLeanRight, &ABRPlayerSystems::ReleaseLeanRight);
			Bind(CrouchAction, &ABRPlayerSystems::PressCrouch);
			if (CrouchAction) { E->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ABRPlayerSystems::ReleaseCrouch); E->BindAction(CrouchAction, ETriggerEvent::Canceled, this, &ABRPlayerSystems::ReleaseCrouch); }
			if (ScrollAction) E->BindAction(ScrollAction, ETriggerEvent::Triggered, this, &ABRPlayerSystems::OnScroll);
			if (LookAction) E->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABRPlayerSystems::OnLook);
			// lists can also be moved with the keys. The player cannot walk while the box is in the hands; in a conversation only the arrows do it
			const auto Step = [this](FKey K, void (ABRPlayerSystems::*F)()) { InputComponent->BindKey(K, IE_Pressed, this, F).bConsumeInput = false; };
			Step(EKeys::W, &ABRPlayerSystems::PressUpLetter); Step(EKeys::S, &ABRPlayerSystems::PressDownLetter);
			Step(EKeys::A, &ABRPlayerSystems::PressLeft); Step(EKeys::D, &ABRPlayerSystems::PressRight); Step(EKeys::Left, &ABRPlayerSystems::PressLeft); Step(EKeys::Right, &ABRPlayerSystems::PressRight);
			Step(EKeys::Up, &ABRPlayerSystems::PressUp); Step(EKeys::Down, &ABRPlayerSystems::PressDown);
		}
	}
	if (!Pawn->FindComponentByClass<UBRFootstepComponent>())
	{
		UBRFootstepComponent* F = NewObject<UBRFootstepComponent>(Pawn, TEXT("BRFootsteps"));
		F->Materials = FootstepSettings->Materials; F->Shoes = FootstepSettings->Shoes; F->BarefootSounds = FootstepSettings->BarefootSounds; F->DefaultSurface = FootstepSettings->DefaultSurface; F->Attenuation = FootstepSettings->Attenuation;
		F->ClothSound = FootstepSettings->ClothSound; F->ClothVolume = FootstepSettings->ClothVolume;
		F->SurfaceVolume = FootstepSettings->SurfaceVolume; F->BarefootVolume = FootstepSettings->BarefootVolume; F->WalkStride = FootstepSettings->WalkStride; F->RunStride = FootstepSettings->RunStride; F->Volume = FootstepSettings->Volume;
		F->RegisterComponent();
	}
	if (const ACharacter* C = Cast<ACharacter>(Pawn)) DayMesh = C->GetMesh()->GetSkeletalMeshAsset();
	ApplyClothes();
	if (LocomotionClass)
		if (ACharacter* Body = Cast<ACharacter>(Pawn)) if (Body->GetMesh()->GetAnimClass() == LocomotionFor.Get()) Body->GetMesh()->SetAnimInstanceClass(LocomotionClass);
	if (ACharacter* Body = Cast<ACharacter>(Pawn))
	{
		UCharacterMovementComponent* M = Body->GetCharacterMovement();
		M->MaxStepHeight = StepHeight;
		M->GetNavAgentPropertiesRef().bCanCrouch = true;
		M->SetCrouchedHalfHeight(CrouchHeight * 0.5f);
		Booms.Reset();
		TArray<USpringArmComponent*> Arms; Body->GetComponents(Arms);
		for (USpringArmComponent* A : Arms) Booms.Add(A, A->TargetOffset.Z);
		if (const ABackroomsCharacter* B = Cast<ABackroomsCharacter>(Body)) EyeBase = B->GetFirstPersonCameraComponent()->GetRelativeLocation();
		bEyeMoved = false;
	}
	if (PC->PlayerCameraManager && !Feel.IsValid())
	{
		Feel = Cast<UBRCameraFeel>(PC->PlayerCameraManager->AddNewCameraModifier(UBRCameraFeel::StaticClass()));
		if (Feel.IsValid()) Feel->Camcorder = Camcorder;
	}
	if (bStartInFirstPerson) UseFirstPerson();
}

void ABRPlayerSystems::UpdateCrouch(float DeltaSeconds)
{
	ACharacter* C = Cast<ACharacter>(BoundPawn.Get());
	if (!C) { CrouchPose = 0.f; return; }
	UCharacterMovementComponent* M = C->GetCharacterMovement();
	// tasks, the peephole and the scenes are done standing; reading or using the phone changes nothing
	const bool bStand = bLockedByEvent || Chore.IsValid() || Mode == EBRMode::Peephole;
	if (bStand && bCrouchToggle) bWantCrouch = false;
	const bool bWant = bWantCrouch && !bStand;
	if (bWant && !M->IsFalling()) { if (!C->bIsCrouched) C->Crouch(); }
	else if (C->bIsCrouched) C->UnCrouch(); // under a table it waits until there is room
	M->MaxWalkSpeedCrouched = FMath::Min(CrouchSpeed, M->MaxWalkSpeed);
	const UBRLocomotionAnim* A = Cast<UBRLocomotionAnim>(C->GetMesh()->GetAnimInstance());
	CrouchPose = A ? A->GetCrouch() : C->bIsCrouched ? 1.f : 0.f;
	// the capsule changes size at once: the cameras behind and in front follow the body instead
	const float Full = C->GetClass()->GetDefaultObject<ACharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Sunk = Full - C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	for (const TPair<TWeakObjectPtr<USpringArmComponent>, float>& B : Booms) if (B.Key.IsValid()) B.Key->TargetOffset.Z = B.Value + Sunk - 34.f * CrouchPose;
	// the eyes hang from a hidden mesh that does not crouch: take them to the head of the body
	const ABackroomsCharacter* B = Cast<ABackroomsCharacter>(C);
	UCameraComponent* Eye = B ? B->GetFirstPersonCameraComponent() : nullptr;
	if (!Eye || !Eye->GetAttachParent()) return;
	if (CrouchPose < 0.001f && !C->bIsCrouched) { if (bEyeMoved) Eye->SetRelativeLocation(EyeBase); bEyeMoved = false; return; }
	const FTransform W(C->GetActorQuat(), C->GetMesh()->GetComponentLocation());
	const FVector Base = W.InverseTransformPosition(Eye->GetAttachParent()->GetSocketTransform(Eye->GetAttachSocketName()).TransformPosition(EyeBase));
	const FVector Head = W.InverseTransformPosition(C->GetMesh()->GetSocketLocation(TEXT("head"))) + FVector(6.f, 0.f, 4.5f); // from the bone to the eyes
	HeadAt = bEyeMoved ? FMath::VInterpTo(HeadAt, Head, DeltaSeconds, 14.f) : Head; // softens the bounce of the steps
	bEyeMoved = true;
	FVector At = FMath::Lerp(Base, FVector(HeadAt.X, HeadAt.Y * 0.4f, HeadAt.Z), FMath::Clamp(CrouchPose, 0.f, 1.f));
	At.X = FMath::Min(At.X, 21.f); // never out of the capsule: it would see through walls
	Eye->SetWorldLocation(W.TransformPosition(At));
}

// ================================================================ Clothes
bool ABRPlayerSystems::IsInSleepwear() const { const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this); return N && SleepwearMesh && N->GetFlag(ClothesFlag) == 1; }

void ABRPlayerSystems::SetClothes(int32 Which)
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->SetFlag(ClothesFlag, Which);
	ApplyClothes();
}

/** Same skeleton: the animation goes on. Sleeves, shadow and steps change with the mesh. */
void ABRPlayerSystems::ApplyClothes()
{
	const ACharacter* C = Cast<ACharacter>(BoundPawn.Get());
	if (!C || !DayMesh) return;
	const bool bNight = IsInSleepwear();
	USkeletalMesh* Want = bNight ? SleepwearMesh : DayMesh;
	if (C->GetMesh()->GetSkeletalMeshAsset() != Want) { C->GetMesh()->SetSkeletalMeshAsset(Want); C->GetMesh()->EmptyOverrideMaterials(); }
	if (UBRFootstepComponent* F = C->FindComponentByClass<UBRFootstepComponent>()) F->bBarefoot = bNight;
}

void ABRPlayerSystems::HandleRestored() { ApplyClothes(); }

// ================================================================ Chores and capsule
bool ABRPlayerSystems::BeginChore(ABRChore* InChore)
{
	if (Mode != EBRMode::Normal || bLockedByEvent || Chore.IsValid() || Dialogue->IsChoosing()) return false;
	PutCamcorderAway();
	UseFirstPerson();
	Chore = InChore;
	UpdatePawnInput();
	return true;
}

void ABRPlayerSystems::EndChore(ABRChore* InChore) { if (Chore.Get() == InChore) { Chore.Reset(); UpdatePawnInput(); } }

void ABRPlayerSystems::BeginCapsule(ABRTimeCapsule* Tin)
{
	if (!Tin || Mode != EBRMode::Normal || Chore.IsValid()) return;
	SetMode(EBRMode::Capsule);
	Capsule->Begin(this, Tin);
	PlayUI(PickupSound, 0.6f);
}

/** Down from the eye. It is still in the hand; whoever needs both hands hides it while it lasts (UpdateView). */
void ABRPlayerSystems::PutCamcorderAway() { if (Camcorder->IsRaised()) Camcorder->SetRaised(false); }
bool ABRPlayerSystems::IsCamcorderRaised() const { return Camcorder->IsRaised(); }
bool ABRPlayerSystems::IsCamcorderStowed() const { return Camcorder->IsStowed(); }
bool ABRPlayerSystems::IsCamcorderEquipped() const { return Camcorder->IsEquipped(); }
bool ABRPlayerSystems::IsViewfinder() const { return Camcorder->IsFullscreen() && Mode == EBRMode::Normal; }
bool ABRPlayerSystems::IsNightView() const { return Camcorder->IsNight(); }
bool ABRPlayerSystems::IsRecording() const { return Camcorder->IsRecording(); }
bool ABRPlayerSystems::IsMicrophoneOn() const { return Camcorder->IsMicrophoneOn(); }
float ABRPlayerSystems::GetZoom() const { return Camcorder->GetZoom(); }

void ABRPlayerSystems::PlayItemSound(const UBRItemData* Item, bool bUp) const
{
	USoundBase* S = Item ? (bUp ? Item->TakeSound.Get() : Item->PutDownSound.Get()) : nullptr;
	PlayUI(S ? S : bUp ? PickupSound.Get() : PutDownSound.Get(), 0.7f);
}

void ABRPlayerSystems::PressMap()
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (!N || !MapItem || bLockedByEvent) return;
	if (Mode == EBRMode::Inspect && Inspected == MapItem) { ReturnToGame(); return; }
	if (N->HasItem(MapItem->Id)) BeginInspect(MapItem, nullptr);
}

void ABRPlayerSystems::UseFirstPerson()
{
	// the test character starts in third person; use its own function to change it
	ABackroomsCharacter* C = Cast<ABackroomsCharacter>(BoundPawn.Get());
	UFunction* Switch = C ? C->FindFunction(TEXT("SwitchCameraView")) : nullptr;
	if (Switch && Switch->NumParms == 0)
	{
		for (int32 i = 0; i < 3 && !C->GetFirstPersonCameraComponent()->IsActive(); ++i) C->ProcessEvent(Switch, nullptr);
	}
}

// ================================================================ Modes
void ABRPlayerSystems::SetMode(EBRMode NewMode)
{
	if (Mode == NewMode) return;
	const EBRMode Old = Mode;
	Mode = NewMode;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (Old == EBRMode::Inspect)
	{
		for (UStaticMeshComponent* M : InspectMeshes) if (M) M->DestroyComponent();
		InspectMeshes.Reset();
		if (InspectSource && Inspected && !InspectSource->IsTaken()) PlayItemSound(Inspected, false);
		if (InspectSource) InspectSource->SetInspecting(false);
		Inspected = nullptr; InspectSource = nullptr; bReading = false;
	}
	if (Old == EBRMode::Capsule) Capsule->End();
	if (Old == EBRMode::Footage) { Camcorder->SetReview(false); if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this)) F->SetPlaying(false); }
	const bool bClose = Mode == EBRMode::Inspect || Mode == EBRMode::Capsule;
	ShowBody(!bClose);
	if (bClose) Camcorder->Stow();
	if (Old == EBRMode::Peephole && PC && BoundPawn.IsValid()) PC->SetViewTarget(BoundPawn.Get());
	if (PC && (Old == EBRMode::Debug || Mode == EBRMode::Debug))
	{
		const bool bPanel = Mode == EBRMode::Debug;
		PC->SetShowMouseCursor(bPanel);
		if (bPanel) PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)); else PC->SetInputMode(FInputModeGameOnly());
		if (DebugPanel) DebugPanel->SetVisibility(bPanel ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	}
	UpdatePawnInput();
	UpdateCamcorderKeys();
	if (Old == EBRMode::Phone) if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->RaiseEvent(TEXT("Phone.Closed"));
}

void ABRPlayerSystems::ShowBody(bool bShow)
{
	if (bShow)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& P : HiddenBody) if (P.IsValid()) P->SetOwnerNoSee(false);
		HiddenBody.Reset();
		return;
	}
	APawn* Pawn = BoundPawn.Get();
	if (!Pawn || HiddenBody.Num()) return;
	const auto Hide = [this](const AActor* A)
	{
		TInlineComponentArray<UPrimitiveComponent*> All(A);
		for (UPrimitiveComponent* P : All) if (P->IsVisible() && !P->bOwnerNoSee && !P->bOnlyOwnerSee) { P->SetOwnerNoSee(true); HiddenBody.Add(P); }
	};
	Hide(Pawn);
	TArray<AActor*> Worn; Pawn->GetAttachedActors(Worn, true, true);
	for (const AActor* A : Worn) Hide(A);
}

void ABRPlayerSystems::ReturnToGame() { SetMode(EBRMode::Normal); }

void ABRPlayerSystems::UpdatePawnInput()
{
	APawn* Pawn = BoundPawn.Get();
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const bool bBlock = bLockedByEvent || Mode == EBRMode::Inspect || Mode == EBRMode::Peephole || Mode == EBRMode::Debug || Mode == EBRMode::Capsule || Mode == EBRMode::Footage || Chore.IsValid();
	if (!PC || bBlock == bPawnBlocked) return;
	bPawnBlocked = bBlock;
	if (bBlock)
	{
		// a key released while blocked would never reach the character: stop running now
		for (const TCHAR* Name : { TEXT("DoEndSprint"), TEXT("DoJumpEnd") })
		{
			if (UFunction* F = Pawn->FindFunction(Name)) if (F->NumParms == 0) Pawn->ProcessEvent(F, nullptr);
		}
		Pawn->DisableInput(PC);
	}
	else Pawn->EnableInput(PC);
}

// ================================================================ Keys
void ABRPlayerSystems::PressPrimary()
{
	APawn* Pawn = BoundPawn.Get();
	switch (Mode)
	{
	case EBRMode::Inspect: if (bReading) bReading = false; else if (Inspected && Inspected->bCollectible) TakeInspected(); else ReturnToGame(); break;
	case EBRMode::Capsule: Capsule->Primary(); break;
	case EBRMode::Footage: SelectFootage(); break;
	case EBRMode::Peephole: ReturnToGame(); break;
	case EBRMode::Phone: if (PhoneScreen) { PhoneScreen->Select(); PhoneRedraw = 0.f; PlayUI(PhoneKeySound, 0.5f); } break;
	case EBRMode::Normal:
		if (bLockedByEvent || Chore.IsValid()) break;
		if (Dialogue->IsChoosing()) Dialogue->Confirm();
		else if (Focus.IsValid()) Focus->Trigger(EBRInputSlot::Primary, Pawn);
		break;
	default: break;
	}
}

void ABRPlayerSystems::PressSecondary()
{
	if (Mode == EBRMode::Inspect) RunInspectAction();
	else if (Mode == EBRMode::Capsule) Capsule->Secondary();
	else if (Mode == EBRMode::Footage) { if (FootageMenu) FootageMenu->SwitchList(); PlayUI(Camcorder->ButtonSound, 0.4f); }
	else if (Mode == EBRMode::Normal && !bLockedByEvent && !Chore.IsValid() && Focus.IsValid()) Focus->Trigger(EBRInputSlot::Secondary, BoundPawn.Get());
}

void ABRPlayerSystems::PressBack()
{
	if (Mode == EBRMode::Phone)
	{
		PlayUI(PhoneKeySound, 0.5f); PhoneRedraw = 0.f;
		if (!PhoneScreen || !PhoneScreen->Back()) ReturnToGame();
	}
	else if (Mode == EBRMode::Inspect && bReading) bReading = false;
	else if (Mode == EBRMode::Capsule && Capsule->Back()) return;
	else if (Mode == EBRMode::Footage) { PlayUI(Camcorder->ButtonSound, 0.4f); if (!FootageMenu || !FootageMenu->Back()) ReturnToGame(); }
	else if (Mode != EBRMode::Normal) ReturnToGame();
	else if (Chore.IsValid()) Chore->Cancel();
}

bool ABRPlayerSystems::HasPhone() const
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	return PhoneItem.IsNone() || (N && N->HasItem(PhoneItem));
}

bool ABRPlayerSystems::IsFree() const
{
	return Mode == EBRMode::Normal && !bLockedByEvent && !Chore.IsValid() && !Dialogue->IsPlaying() && FadeAlpha < 0.05f && FadeTarget < 0.5f;
}

void ABRPlayerSystems::PressPhone()
{
	if (Mode == EBRMode::Phone) { ReturnToGame(); return; }
	if (Mode != EBRMode::Normal || bLockedByEvent || Chore.IsValid() || !HasPhone()) return;
	if (PhoneScreen) PhoneScreen->Open();
	PlayUI(PhoneTakeSound, 0.6f);
	PhoneRedraw = 0.f; NoticeTime = 0.f;
	SetMode(EBRMode::Phone);
}

void ABRPlayerSystems::PressFootage()
{
	if (Mode == EBRMode::Footage) { ReturnToGame(); return; }
	UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this);
	if (Mode != EBRMode::Normal || bLockedByEvent || Chore.IsValid() || Dialogue->IsChoosing() || !F || !FootageMenu || !Camcorder->IsEquipped() || Camcorder->IsStowed()) return;
	F->Finish(this); // it cannot play and record at the same time
	UseFirstPerson();
	// right after filming something important it is what the player wants to see
	FootageMenu->Open(F->GetSinceDone() < 8.f ? F->GetLast() : nullptr);
	SetMode(EBRMode::Footage);
	Camcorder->SetReview(true, FootageMenu);
}

void ABRPlayerSystems::MoveFootage(int32 X, int32 Y)
{
	if (Mode != EBRMode::Footage || !FootageMenu) return;
	FootageMenu->Move(X, Y);
	PlayUI(Camcorder->ButtonSound, 0.25f);
}

void ABRPlayerSystems::SelectFootage()
{
	if (!FootageMenu || Camcorder->GetReviewRise() < 1.f) return;
	FootageMenu->Select();
	PlayUI(Camcorder->ButtonSound, 0.5f);
}

FString ABRPlayerSystems::GetFootagePage() const { return Mode == EBRMode::Footage && FootageMenu ? FootageMenu->GetPage() : FString(); }

void ABRPlayerSystems::PressCamcorder()
{
	// the same state as the right mouse button: at the eye, or low in the hand
	if (Mode != EBRMode::Normal || bLockedByEvent || Chore.IsValid() || !Camcorder->IsEquipped()) return;
	Camcorder->SetRaised(!Camcorder->IsRaised());
	UpdateCamcorderKeys();
}

void ABRPlayerSystems::UpdateCamcorderKeys()
{
	// a question, a scene or the phone need the same keys: they win
	const bool bWant = Camcorder->IsRaised() && Mode == EBRMode::Normal && !bLockedByEvent && !Chore.IsValid() && !Dialogue->IsChoosing();
	if (bWant == bCamcorderKeys) return;
	bCamcorderKeys = bWant;
	if (!bWant) { SetLean(false, false); SetLean(true, false); }
	const APlayerController* PC = BoundPawn.IsValid() ? Cast<APlayerController>(BoundPawn->GetController()) : nullptr;
	UEnhancedInputLocalPlayerSubsystem* S = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	if (!S || !CamcorderMapping) return;
	// a key that is already down does not start anything new when the meaning of the keys changes
	FModifyContextOptions O; O.bIgnoreAllPressedKeysUntilRelease = true;
	if (bWant) S->AddMappingContext(CamcorderMapping, 10, O); else S->RemoveMappingContext(CamcorderMapping, O);
}

void ABRPlayerSystems::SetLean(bool bRight, bool bHeld) { Camcorder->SetLeanKey(bRight, bHeld && bCamcorderKeys); }

void ABRPlayerSystems::PressMicrophone() { if (Mode == EBRMode::Normal && Camcorder->IsRaised()) Camcorder->ToggleMicrophone(); }

void ABRPlayerSystems::PressViewfinder()
{
	if (Mode == EBRMode::Inspect || Mode == EBRMode::Peephole || Mode == EBRMode::Capsule || Mode == EBRMode::Footage) { PressBack(); return; }
	PressCamcorder();
}

void ABRPlayerSystems::PressRecord()
{
	if (Mode == EBRMode::Capsule) { Capsule->Primary(); return; } // the mouse button also answers, with the box in the hands
	if (Mode == EBRMode::Footage) { SelectFootage(); return; }
	// starts only at the eye; can be stopped anywhere
	if (Mode == EBRMode::Normal && (Camcorder->IsRaised() || Camcorder->IsRecording())) Camcorder->ToggleRecord();
}

void ABRPlayerSystems::PressUp() { MoveFootage(0, -1); if (Mode == EBRMode::Capsule ? !Capsule->IsExamining() : Mode == EBRMode::Phone || (Mode == EBRMode::Normal && Dialogue->IsChoosing())) Scroll(1.f); }
void ABRPlayerSystems::PressDown() { MoveFootage(0, 1); if (Mode == EBRMode::Capsule ? !Capsule->IsExamining() : Mode == EBRMode::Phone || (Mode == EBRMode::Normal && Dialogue->IsChoosing())) Scroll(-1.f); }
void ABRPlayerSystems::PressUpLetter() { if (Mode == EBRMode::Capsule || Mode == EBRMode::Footage) PressUp(); }
void ABRPlayerSystems::PressDownLetter() { if (Mode == EBRMode::Capsule || Mode == EBRMode::Footage) PressDown(); }

void ABRPlayerSystems::PressNight()
{
	if (Mode != EBRMode::Normal || !Camcorder->IsRaised()) return;
	Camcorder->ToggleNight();
}

void ABRPlayerSystems::PressDebug()
{
#if !UE_BUILD_SHIPPING
	if (!bDebugPanel) return;
	if (Mode == EBRMode::Debug) { ReturnToGame(); return; }
	if (!DebugPanel && GEngine->GameViewport)
	{
		DebugPanel = SNew(SBRDebugPanel).Systems(this);
		GEngine->GameViewport->AddViewportWidgetContent(DebugPanel.ToSharedRef(), 20);
	}
	ReturnToGame();
	SetMode(EBRMode::Debug);
#endif
}

void ABRPlayerSystems::Scroll(float D)
{
	if (FMath::IsNearlyZero(D)) return;
	const int32 Step = D > 0 ? -1 : 1; // wheel up = previous option
	if (Mode == EBRMode::Inspect) InspectZoom = FMath::Clamp(InspectZoom + 0.12f * FMath::Sign(D), 0.7f, 1.8f);
	else if (Mode == EBRMode::Capsule) Capsule->Zoom(D);
	else if (Mode == EBRMode::Footage) MoveFootage(Step, 0);
	else if (Mode == EBRMode::Phone) { if (PhoneScreen) { PhoneScreen->Move(Step); PhoneRedraw = 0.f; PlayUI(PhoneKeySound, 0.3f); } }
	else if (Mode == EBRMode::Normal && Dialogue->IsChoosing()) Dialogue->MoveSelection(Step);
	else if (Mode == EBRMode::Normal && Camcorder->IsRaised()) Camcorder->ZoomBy(D);
}

void ABRPlayerSystems::Look(FVector2D D)
{
	if (Mode == EBRMode::Capsule) { Capsule->Look(D); return; }
	if (Mode != EBRMode::Inspect || bReading) return;
	const float K = 0.03f;
	InspectTarget = FQuat(FVector::UpVector, -D.X * K) * FQuat(FVector::RightVector, -D.Y * K) * InspectTarget;
	InspectTarget.Normalize();
}

void ABRPlayerSystems::OnLook(const FInputActionValue& V) { Look(V.Get<FVector2D>()); }
void ABRPlayerSystems::OnScroll(const FInputActionValue& V) { Scroll(V.Get<float>()); }

// ================================================================ Inspection
void ABRPlayerSystems::BeginInspect(UBRItemData* Item, ABRInspectable* Source)
{
	if (!Item || Mode != EBRMode::Normal) return;
	SetMode(EBRMode::Inspect);
	Inspected = Item; InspectSource = Source;
	if (Source) Source->SetInspecting(true);
	for (UStaticMeshComponent* M : ABRInspectable::BuildParts(this, InspectOffset, Item))
	{
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		InspectMeshes.Add(M);
	}
	ABRInspectable::UpdateParts(ObjectPtrDecay(InspectMeshes), Item, 0.f);
	const FBox B = ABRInspectable::PartsBounds(Item);
	InspectOffset->SetRelativeLocation(-B.GetCenter());
	InspectRotation = InspectTarget = Item->InspectRotation.Quaternion();
	InspectZoom = 1.f; bReading = false;
	PlayItemSound(Item, true);
}

const FBRInspectAction* ABRPlayerSystems::GetInspectAction() const
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	if (Inspected && N) for (const FBRInspectAction& A : Inspected->Actions) if (N->CheckConditions(A.Conditions)) return &A;
	return nullptr;
}

void ABRPlayerSystems::RunInspectAction()
{
	const FBRInspectAction* Found = GetInspectAction();
	if (!Found) return;
	const FBRInspectAction A = *Found;
	if (A.Type == EBRInspectActionType::Read) bReading = !bReading;
	if (A.Type == EBRInspectActionType::Flip) InspectTarget = FQuat(FVector::UpVector, PI * 0.999f) * InspectTarget;
	PlayUI(A.Sound ? A.Sound : PickupSound, 0.7f);
	if (!A.Hint.IsEmpty()) ShowHint(A.Hint);
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->ApplyFlags(A.SetFlags); N->RaiseEvent(A.RaiseEvent); }
}

void ABRPlayerSystems::TakeInspected()
{
	UBRItemData* Item = Inspected;
	ABRInspectable* Source = InspectSource;
	ReturnToGame();
	if (!Source) { const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this); if (N && N->HasItem(Item->Id)) return; } // only looking at something already owned
	if (Source) Source->Take(); else if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->GiveItem(Item->Id);
	PlayUI(PickupSound, 0.6f);
	ShowHint(FText::Format(LOCTEXT("Taken", "{0} taken"), Item->DisplayName));
}

void ABRPlayerSystems::BeginPeephole(ABRMover* Door)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!Door || !PC || Mode != EBRMode::Normal) return;
	SetMode(EBRMode::Peephole);
	PutCamcorderAway();
	PC->SetViewTarget(Door); // the door has its own camera behind the peephole
}

// ================================================================ HUD feedback
void ABRPlayerSystems::ShowHint(FText Text, float Seconds) { HintText = Text; HintTime = Seconds; UE_LOG(LogBRGameplay, Log, TEXT("Hint %s"), *Text.ToString()); }

void ABRPlayerSystems::Fade(bool bToBlack, float Seconds)
{
	FadeTarget = bToBlack ? 1.f : 0.f;
	FadeSpeed = Seconds > 0.f ? 1.f / Seconds : 0.f;
	if (Seconds <= 0.f) FadeAlpha = FadeTarget;
}

void ABRPlayerSystems::ShowTitle(FText Date, FText Title, float Seconds) { TitleDate = Date; TitleText = Title; TitleTime = TitleLength = Seconds; }

float ABRPlayerSystems::GetTitleAlpha() const
{
	return FMath::Clamp(FMath::Min(TitleTime, TitleLength - TitleTime) / FMath::Min(1.f, TitleLength * 0.3f), 0.f, 1.f);
}

void ABRPlayerSystems::HandleObjective(FBRObjective Objective, bool bCompleted)
{
	ObjectivesTime = 6.f;
	if (bCompleted) ShowHint(FText::Format(LOCTEXT("ObjDone", "Completed: {0}"), Objective.Title), 3.f);
}

void ABRPlayerSystems::HandleMessage(FBRPhoneMessage Message)
{
	if (!HasPhone())
	{
		if (PhoneProp && PhoneBuzzSound) UGameplayStatics::PlaySoundAtLocation(this, PhoneBuzzSound, PhoneProp->GetActorLocation(), 1.f, 1.f, 0.f, PhoneProp->Attenuation);
		return;
	}
	PlayUI(PhoneBuzzSound);
	BuzzTime = 1.3f; PhoneRedraw = 0.f;
	if (Mode != EBRMode::Phone) NoticeTime = 6.f;
	else if (PhoneScreen) PhoneScreen->Refresh();
}

void ABRPlayerSystems::HandleReset()
{
	ReturnToGame();
	Dialogue->StopAll();
	if (Chore.IsValid()) Chore->Cancel();
	Hands->Stop(); Camcorder->Reset(); ApplyClothes();
	if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this)) F->HandleReset(this);
	bLockedByEvent = false;
	Eyelids = 0.f;
	SkipTime = HintTime = ObjectivesTime = NoticeTime = BuzzTime = TitleTime = 0.f;
	Fade(false, 0.f);
	UpdatePawnInput(); UpdateCamcorderKeys();
}

void ABRPlayerSystems::RestartTests(bool bObjectsOnly)
{
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) N->ResetState(bObjectsOnly);
	if (bObjectsOnly) return;
	APawn* Pawn = BoundPawn.Get();
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC && PC->StartSpot.IsValid())
	{
		Pawn->TeleportTo(PC->StartSpot->GetActorLocation(), PC->StartSpot->GetActorRotation());
		PC->SetControlRotation(PC->StartSpot->GetActorRotation());
	}
	for (TActorIterator<ABREventSequence> It(GetWorld()); It; ++It) if (It->bOnLevelStart) It->Run();
}

FString ABRPlayerSystems::GetPhonePage() const { return PhoneScreen ? PhoneScreen->GetPageName() : FString(); }
void ABRPlayerSystems::PlayUI(USoundBase* Sound, float Volume) const { if (Sound) UGameplayStatics::PlaySound2D(this, Sound, Volume); }

FString ABRPlayerSystems::GetPrompt() const
{
	if (!Focus.IsValid() || Mode != EBRMode::Normal) return FString();
	const FBRInteractOption* E = Focus->FindOption(EBRInputSlot::Primary);
	const FBRInteractOption* F = Focus->FindOption(EBRInputSlot::Secondary);
	FString S;
	if (E) S += TEXT("[E] ") + E->Verb.ToString();
	if (F) S += (E ? TEXT("     ") : TEXT("")) + (TEXT("[F] ") + F->Verb.ToString());
	return S;
}

// ================================================================ Every frame
void ABRPlayerSystems::UpdateFocus()
{
	Focus.Reset();
	const APawn* Pawn = BoundPawn.Get();
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Pawn || !Cam || Mode != EBRMode::Normal || IsViewfinder() || bLockedByEvent || Chore.IsValid()) return;
	const FVector Start = Cam->GetCameraLocation(), Eye = Pawn->GetPawnViewLocation();
	const FVector End = Start + Cam->GetCameraRotation().Vector() * (320.f + FVector::Dist(Start, Eye));
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BRInteraction), true, Pawn);
	const auto Usable = [&](const FHitResult& H) -> UBRInteractableComponent*
	{
		UBRInteractableComponent* I = UBRInteractableComponent::Resolve(H);
		return I && I->bEnabled && FVector::Dist(Eye, H.ImpactPoint) <= I->MaxDistance
			&& (I->FindOption(EBRInputSlot::Primary) || I->FindOption(EBRInputSlot::Secondary)) ? I : nullptr;
	};
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Q)) Focus = Usable(Hit);
	if (!Focus.IsValid() && AimAssist > 0.f && GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(AimAssist), Q)) Focus = Usable(Hit);
}

void ABRPlayerSystems::UpdatePicture()
{
	FPostProcessSettings& S = Post->Settings;
	const bool bInspect = Mode == EBRMode::Inspect || Mode == EBRMode::Capsule;
	S = FPostProcessSettings();
	// the picture of the camcorder goes only to the eyes of the player: a post process in the world would also change what its own small screen shows
	FPostProcessSettings Film;
	const APlayerController* C = GetWorld()->GetFirstPlayerController();
	if (!bInspect && C && C->PlayerCameraManager && Camcorder->ApplyPicture(Film)) C->PlayerCameraManager->AddCachedPPBlend(Film, 1.f);
	Post->bEnabled = bInspect;
	if (bInspect)
	{
		// depth of field would also blur the object, because it is so close: a material blurs only what is behind it
		if (!InspectBlur && InspectBlurMaterial) InspectBlur = UMaterialInstanceDynamic::Create(InspectBlurMaterial, this);
		if (InspectBlur) S.AddBlendable(InspectBlur, 1.f);
		S.bOverride_VignetteIntensity = true; S.VignetteIntensity = 0.9f;
		S.bOverride_MotionBlurAmount = true; S.MotionBlurAmount = 0.f;
	}
}

void ABRPlayerSystems::UpdateView(float DeltaSeconds)
{
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam) return;
	SetActorLocationAndRotation(Cam->GetCameraLocation(), Cam->GetCameraRotation());
	const float Tan = FMath::Tan(FMath::DegreesToRadians(Cam->GetFOVAngle() * 0.5f)); // half width at distance 1

	const bool bInspect = Mode == EBRMode::Inspect && Inspected;
	InspectLamp->SetVisibility(bInspect || Mode == EBRMode::Capsule);
	if (Mode == EBRMode::Capsule)
	{
		const float D = Capsule->GetDepth();
		Capsule->Update(Tan, DeltaSeconds);
		InspectLamp->SetRelativeLocation(FVector(D * 0.25f, -D * 0.5f, D * 0.75f));
		InspectLamp->SetIntensity(InspectLight * 1.5f);
		if (InspectBlur) InspectBlur->SetScalarParameterValue(TEXT("Cut"), D * 1.6f);
	}
	if (bInspect)
	{
		const FBox B = ABRInspectable::PartsBounds(Inspected);
		const float Radius = FMath::Max(B.GetExtent().Size(), 1.f);
		// always the same size on screen; comes closer (and smaller) if there is a wall right in front
		float Dist = 30.f;
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BRInspect), false, BoundPawn.Get());
		if (InspectSource) Q.AddIgnoredActor(InspectSource);
		const FVector Dir = GetActorForwardVector();
		if (GetWorld()->SweepSingleByChannel(Hit, GetActorLocation(), GetActorLocation() + Dir * 48.f, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(3.f), Q))
			Dist *= FMath::Clamp(Hit.Distance / 48.f, 0.55f, 1.f);
		// never so big that its front goes through the lens of the camera (long and flat things while they turn)
		const float Scale = FMath::Min(Dist * Tan * (9.f / 16.f) * 0.58f * InspectZoom, Dist - GNearClippingPlane - 1.5f) / Radius;
		InspectRotation = FMath::QInterpTo(InspectRotation, InspectTarget, DeltaSeconds, 14.f);
		InspectPivot->SetRelativeLocationAndRotation(FVector(Dist, 0, Dist * Tan * 0.07f), InspectRotation); // above the text
		InspectPivot->SetRelativeScale3D(FVector(Scale));
		InspectLamp->SetRelativeLocation(FVector(Dist * 0.1f, -Dist * 0.55f, Dist * 0.6f));
		InspectLamp->SetIntensity(InspectLight * FMath::Square(Dist / 30.f));
		InspectDistance = Dist;
		if (InspectBlur) InspectBlur->SetScalarParameterValue(TEXT("Cut"), Dist * 1.45f);
		ABRInspectable::UpdateParts(ObjectPtrDecay(InspectMeshes), Inspected, DeltaSeconds);
	}

	// phone and camcorder are held close to the eye and small, so they never go through walls
	PhoneRaise = FMath::FInterpTo(PhoneRaise, Mode == EBRMode::Phone ? 1.f : 0.f, DeltaSeconds, 11.f);
	const float Shake = BuzzTime > 0.f ? FMath::Sin(GetWorld()->GetTimeSeconds() * 90.f) * 0.05f : 0.f;
	PhoneView->SetVisibility(PhoneRaise > 0.02f);
	PhoneView->SetRelativeScale3D(FVector(1.3f)); // close enough to read
	PhoneView->SetRelativeLocationAndRotation(FVector(PhoneDistance, PhoneDistance * PhoneRight * Tan + Shake, FMath::Lerp(-24.f, -1.9f, PhoneRaise)), FRotator(FMath::Lerp(-35.f, 0.f, PhoneRaise), 7.f, 0));

	// hands: relative to the eyes of the character, also when the test camera is behind it
	APawn* Pawn = BoundPawn.Get();
	ACharacter* C = Cast<ACharacter>(Pawn);
	if (!C) return;
	FTransform View(Cam->GetCameraRotation(), Cam->GetCameraLocation());
	const ABackroomsCharacter* B = Cast<ABackroomsCharacter>(C);
	const bool bFirst = !B || B->GetFirstPersonCameraComponent()->IsActive();
	if (!bFirst) View = FTransform(C->GetControlRotation(), B->GetFirstPersonCameraComponent()->GetComponentLocation());
	// owned = in the hand, always: also after loading a game or restarting the tests
	if (const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) if (N->HasItem(CamcorderItem) != Camcorder->IsEquipped()) Camcorder->SetEquipped(!Camcorder->IsEquipped());
	Camcorder->Update(Hands, View, Pawn, bFirst, Mode == EBRMode::Phone || Mode == EBRMode::Inspect || Mode == EBRMode::Capsule || Mode == EBRMode::Peephole || bLockedByEvent || Chore.IsValid(), DeltaSeconds);
	Microphone->Advance(Camcorder->IsMicrophoneOn() && IsViewfinder(), DeltaSeconds);
	Hands->Update(C->GetMesh(), View, DeltaSeconds);
}

void ABRPlayerSystems::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Pawn && Pawn != BoundPawn.Get()) BindPlayer(Pawn);

	HintTime = FMath::Max(0.f, HintTime - DeltaSeconds);
	SkipTime = FMath::Max(0.f, SkipTime - DeltaSeconds);
	ObjectivesTime = FMath::Max(0.f, ObjectivesTime - DeltaSeconds);
	NoticeTime = FMath::Max(0.f, NoticeTime - DeltaSeconds);
	BuzzTime = FMath::Max(0.f, BuzzTime - DeltaSeconds);
	TitleTime = FMath::Max(0.f, TitleTime - DeltaSeconds);
	if (FadeSpeed > 0.f) FadeAlpha = FMath::FInterpConstantTo(FadeAlpha, FadeTarget, DeltaSeconds, FadeSpeed);

	UpdateCrouch(DeltaSeconds);
	if (Mode == EBRMode::Footage && (bLockedByEvent || !Camcorder->IsEquipped())) ReturnToGame();
	UpdateFocus();
	UpdateView(DeltaSeconds);
	if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(this)) F->Update(this, DeltaSeconds);
	UpdateCamcorderKeys();
	UpdatePicture();

	PhoneRedraw -= DeltaSeconds;
	if (PhoneRaise > 0.02f && PhoneRedraw <= 0.f && PhoneRenderer && PhoneTarget)
	{
		PhoneRedraw = 0.5f; // only the clock changes by itself
		PhoneRenderer->DrawWidget(PhoneTarget, PhoneScreen.ToSharedRef(), FVector2D(480, 640), DeltaSeconds);
	}
}

#undef LOCTEXT_NAMESPACE
