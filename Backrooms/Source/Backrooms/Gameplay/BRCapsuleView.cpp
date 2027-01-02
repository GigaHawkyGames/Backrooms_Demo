#include "BRCapsuleView.h"
#include "BRChapter.h"
#include "BRDialogueComponent.h"
#include "BRInteractiveActors.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "Backrooms"

bool UBRCapsuleView::IsLidOpen() const { return Capsule.IsValid() && Capsule->GetCapsuleState() == EBRCapsuleState::Open; }
ABRInspectable* UBRCapsuleView::Chosen() const { return Entries.IsValidIndex(Selected) ? Entries[Selected].Actor.Get() : nullptr; }
bool UBRCapsuleView::Usable(int32 i) const { return i == Entries.Num() || (Entries.IsValidIndex(i) && Entries[i].Actor.IsValid() && !Entries[i].Actor->IsTaken()); }

void UBRCapsuleView::Begin(ABRPlayerSystems* InSystems, ABRTimeCapsule* InCapsule)
{
	End();
	Systems = InSystems; Capsule = InCapsule;
	if (!InCapsule) return;
	AActor* Owner = GetOwner();
	const auto Pivot = [&](USceneComponent* Parent)
	{
		USceneComponent* P = NewObject<USceneComponent>(Owner, NAME_None, RF_Transient);
		P->SetMobility(EComponentMobility::Movable); P->SetupAttachment(Parent); P->RegisterComponent(); Owned.Add(P); return P;
	};
	const auto Mesh = [&](USceneComponent* Parent, UStaticMeshComponent* From)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(From->GetStaticMesh()); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		for (int32 i = 0; i < From->GetNumMaterials(); ++i) M->SetMaterial(i, From->GetMaterial(i));
		M->SetupAttachment(Parent); M->RegisterComponent(); Owned.Add(M); return M;
	};
	Tin = Pivot(this);
	Box = Mesh(Tin, InCapsule->Box); Lid = Mesh(Tin, InCapsule->Lid);
	for (AActor* A : InCapsule->Contents) if (ABRInspectable* I = Cast<ABRInspectable>(A))
	{
		FEntry& E = Entries.AddDefaulted_GetRef();
		E.Actor = I;
		E.Inside = I->GetActorTransform().GetRelativeTransform(InCapsule->Tin->GetComponentTransform());
		USceneComponent* P = Pivot(this);
		E.Pivot = P;
		for (UStaticMeshComponent* M : ABRInspectable::BuildParts(Owner, P, I->Item)) { M->SetCollisionEnabled(ECollisionEnabled::NoCollision); E.Meshes.Add(M); Owned.Add(M); }
		ABRInspectable::UpdateParts(E.Meshes, I->Item, 0.f);
		const FBox B = ABRInspectable::PartsBounds(I->Item);
		E.Center = B.GetCenter(); E.Radius = FMath::Max(B.GetExtent().Size(), 1.f);
	}
	LidAlpha = IsLidOpen() ? 1.f : 0.f;
	Selected = -1; bExamining = false; Side = 0.f; Enter = 0.f; ItemZoom = 1.f;
	Tilt = TiltNow = FVector2D::ZeroVector;
	Ready = GetWorld()->GetTimeSeconds() + 0.45;
	InCapsule->SetHeld(true);
	if (IsLidOpen()) Choose(1);
}

void UBRCapsuleView::End()
{
	for (USceneComponent* C : Owned) if (C) C->DestroyComponent();
	Owned.Reset(); Entries.Reset(); Tin = nullptr; Box = Lid = nullptr;
	if (Capsule.IsValid()) Capsule->SetHeld(false);
	Capsule.Reset(); bExamining = bDeciding = bConfirming = false; Selected = -1; Waiting = 0; Options.Reset();
}

void UBRCapsuleView::BeginDecision()
{
	// the options and what each one does come from the dialogue: only the way of choosing is here
	const UBRDialogue* D = Capsule->DecisionDialogue;
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
	Options.Reset();
	if (!D || !N || D->Lines.IsEmpty()) return;
	Question = D->Lines[0].Text;
	for (const FBRDialogueChoice& C : D->Lines[0].Choices) if (!C.RaiseEvent.IsNone() && N->CheckConditions(C.Conditions)) Options.Add(C); // "Not yet" does nothing: it is the key Q
	if (Options.IsEmpty()) return;
	bDeciding = true; bConfirming = false; Option = 0;
	Ready = GetWorld()->GetTimeSeconds() + 0.15;
}

void UBRCapsuleView::Decide()
{
	if (!Options.IsValidIndex(Option)) return;
	const FBRDialogueChoice C = Options[Option];
	const FName Finished = Capsule->DecisionDialogue ? Capsule->DecisionDialogue->FinishedEvent : NAME_None;
	Systems->ReturnToGame(); // ends this view
	if (UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this)) { N->ApplyFlags(C.SetFlags); N->RaiseEvent(C.RaiseEvent); N->RaiseEvent(Finished); }
}

void UBRCapsuleView::Primary()
{
	if (!Capsule.IsValid()) return;
	if (GetWorld()->GetTimeSeconds() < Ready) { Waiting = 1; return; } // the previous movement has to end first
	if (bDeciding)
	{
		if (!bConfirming) { bConfirming = true; Ready = GetWorld()->GetTimeSeconds() + 0.25; } else Decide();
		return;
	}
	if (bExamining)
	{
		ABRInspectable* A = Chosen();
		if (A && A->Item && A->Item->bCollectible && !A->IsTaken()) // kept: it does not go back to the box
		{
			const FText Name = A->Item->DisplayName;
			A->Take();
			if (Entries[Selected].Pivot.IsValid()) Entries[Selected].Pivot->SetVisibility(false, true);
			if (Systems.IsValid()) { Systems->ShowHint(FText::Format(LOCTEXT("Taken", "{0} taken"), Name)); Systems->PlayItemSound(A->Item, true); }
			bExamining = false; Selected = -1; Choose(1);
		}
		else Back();
		return;
	}
	if (!IsLidOpen())
	{
		Capsule->SetLid(true); Ready = GetWorld()->GetTimeSeconds() + 0.9; Selected = -1; Choose(1);
		return;
	}
	if (Selected == Entries.Num()) { Capsule->SetLid(false); Selected = -1; Ready = GetWorld()->GetTimeSeconds() + 0.8; return; }
	if (ABRInspectable* A = Chosen())
	{
		bExamining = true; ItemZoom = 1.f;
		Spin = SpinNow = A->Item ? A->Item->InspectRotation.Quaternion() : FQuat::Identity;
		Ready = GetWorld()->GetTimeSeconds() + 0.5;
		if (Systems.IsValid()) Systems->PlayItemSound(A->Item, true);
	}
}

void UBRCapsuleView::Secondary()
{
	if (!Capsule.IsValid() || !Systems.IsValid() || bDeciding) return;
	if (GetWorld()->GetTimeSeconds() < Ready) { Waiting = 2; return; }
	if (bExamining) // turn over, read...
	{
		const ABRInspectable* A = Chosen();
		const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(this);
		if (A && A->Item && N) for (const FBRInspectAction& X : A->Item->Actions) if (N->CheckConditions(X.Conditions))
		{
			if (X.Type == EBRInspectActionType::Flip) Spin = FQuat(FVector::UpVector, PI * 0.999f) * Spin;
			Systems->PlayItemSound(A->Item, true);
			break;
		}
		return;
	}
	if (IsLidOpen()) BeginDecision();
}

bool UBRCapsuleView::Back()
{
	Waiting = 0;
	if (bConfirming) { bConfirming = false; return true; }
	if (bDeciding) { bDeciding = false; Options.Reset(); return true; }
	if (!bExamining) return false;
	if (GetWorld()->GetTimeSeconds() < Ready) return true;
	bExamining = false; Ready = GetWorld()->GetTimeSeconds() + 0.35;
	if (Systems.IsValid() && Chosen()) Systems->PlayItemSound(Chosen()->Item, false);
	return true;
}

void UBRCapsuleView::Choose(int32 Step)
{
	if (bDeciding) { if (!bConfirming && Options.Num()) Option = (Option + Step + Options.Num()) % Options.Num(); return; }
	if (bExamining || !IsLidOpen()) return;
	const int32 N = Entries.Num() + 1;
	int32 I = Selected < 0 ? (Step > 0 ? -1 : 0) : Selected;
	for (int32 k = 0; k < N; ++k) { I = (I + Step + N) % N; if (Usable(I)) { Selected = I; return; } }
}

void UBRCapsuleView::Zoom(float D) { if (bExamining) ItemZoom = FMath::Clamp(ItemZoom + 0.12f * FMath::Sign(D), 0.7f, 1.8f); else Choose(D > 0 ? -1 : 1); }

void UBRCapsuleView::Look(const FVector2D& D)
{
	const float K = 0.03f;
	if (bDeciding) return;
	if (bExamining) { Spin = FQuat(FVector::UpVector, -D.X * K) * FQuat(FVector::RightVector, -D.Y * K) * Spin; Spin.Normalize(); }
	else { Tilt.X = FMath::Clamp(Tilt.X - D.X * 1.6, -70.0, 70.0); Tilt.Y = FMath::Clamp(Tilt.Y - D.Y * 1.1, -26.0, 22.0); }
}

void UBRCapsuleView::Update(float Tan, float Dt)
{
	if (!Tin || !Capsule.IsValid()) return;
	if (Waiting && GetWorld()->GetTimeSeconds() >= Ready)
	{
		const int32 W = Waiting; Waiting = 0;
		if (W == 1) Primary(); else Secondary();
		if (!Tin || !Capsule.IsValid()) return;
	}
	const bool bOpen = IsLidOpen();
	Enter = FMath::FInterpTo(Enter, 1.f, Dt, 7.f);
	Side = FMath::FInterpTo(Side, bExamining || bDeciding ? 1.f : 0.f, Dt, 6.f);
	LidAlpha = FMath::FInterpConstantTo(LidAlpha, bOpen ? 1.f : 0.f, Dt, 1.35f);
	TiltNow = FMath::Vector2DInterpTo(TiltNow, Tilt, Dt, 10.f);
	SpinNow = FMath::QInterpTo(SpinNow, Spin, Dt, 14.f);
	const float L = FMath::SmoothStep(0.f, 1.f, LidAlpha), D = GetDepth();
	// closed: seen from the front; open: from above, so that the inside shows. It slides to the left while one thing is being examined.
	const FVector At(D + 10.f * (1.f - Enter), FMath::Lerp(0.f, -0.47f * Tan * D, Side), FMath::Lerp(-2.5f, -4.f, L) - 9.f * (1.f - Enter));
	// beside another thing it is straight, so that the lid never comes to the side of that thing. Afterwards it is as the player left it.
	const float Free = 1.f - Side, Pitch = FMath::Lerp(24.f, 50.f, L) + TiltNow.Y * Free;
	const FBoxSphereBounds TB = Box->GetStaticMesh() ? Box->GetStaticMesh()->GetBounds() : FBoxSphereBounds(FVector::ZeroVector, FVector(15.f), 15.f);
	const float HalfTin = FMath::Max(TB.BoxExtent.X, TB.BoxExtent.Y);
	Tin->SetRelativeLocationAndRotation(At, (FRotator(Pitch, 0, 0).Quaternion() * FRotator(0, TiltNow.X * Free + 90.f, 0).Quaternion()).GetNormalized());
	// two halves of the screen: the box fits in the left one (0.08 .. 0.86 of it), whatever its size
	Tin->SetRelativeScale3D(FVector(FMath::Lerp(0.92f, FMath::Min(0.72f, 0.36f * Tan * (D - 6.f) / FMath::Max(HalfTin, 1.f)), Side)));
	FTransform K; K.Blend(Capsule->LidClosed, Capsule->LidOpen, L);
	K.AddToTranslation(FVector(0, 0, FMath::Sin(L * PI) * 7.f));
	Lid->SetRelativeTransform(K);
	const FTransform TinT = Tin->GetRelativeTransform();
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		FEntry& E = Entries[i];
		if (!E.Pivot.IsValid()) continue;
		const bool bSel = i == Selected && bOpen;
		// what lies on top of the chosen one (the map is at the bottom) goes up with it, never through it
		const bool bOnTop = bOpen && Entries.IsValidIndex(Selected) && E.Inside.GetLocation().Z > Entries[Selected].Inside.GetLocation().Z + 0.4;
		E.Lift = FMath::FInterpTo(E.Lift, (bSel || bOnTop) && !bExamining && !bDeciding ? 1.f : 0.f, Dt, 9.f);
		E.Out = FMath::FInterpTo(E.Out, bSel && bExamining ? 1.f : 0.f, Dt, 7.f);
		if (!bSel && E.Out < 0.02f) E.Out = 0.f;
		// inside the box, a little higher when it is the one selected
		FTransform In = E.Inside; In.AddToTranslation(FVector(0, 0, 1.5f * E.Lift));
		In = In * TinT;
		// size and place on the screen (halves of its width): grows with the zoom, but never over the box or out of the screen
		const float Depth = D - 2.f, Unit = Depth * Tan, Size = FMath::Min(FMath::Min(Unit * 0.27f * ItemZoom / E.Radius, 3.2f * ItemZoom) * E.Radius / Unit, 0.46f);
		const FTransform Shown = FTransform(-E.Center) * FTransform(SpinNow, FVector(Depth, FMath::Max(0.40f, Size + 0.02f) * Unit, 0.10f * Unit), FVector(Size * Unit / E.Radius));
		const float A = FMath::SmoothStep(0.f, 1.f, E.Out);
		FTransform T; T.Blend(In, Shown, A);
		T.AddToTranslation(FVector(-3.f, 0, 6.f) * FMath::Sin(A * PI)); // out through the opening, not through the side
		E.Pivot->SetRelativeTransform(T);
		const bool bShow = E.Actor.IsValid() && !E.Actor->IsTaken() && LidAlpha > 0.05f;
		E.Pivot->SetVisibility(bShow, true);
	}
}

FText UBRCapsuleView::GetTitle() const
{
	if (bDeciding) return FText::GetEmpty();
	if (bExamining || (IsLidOpen() && Chosen())) { const ABRInspectable* A = Chosen(); return A && A->Item ? A->Item->DisplayName : FText::GetEmpty(); }
	if (IsLidOpen() && Selected == Entries.Num()) return LOCTEXT("Lid", "Lid");
	return Capsule.IsValid() && Capsule->Item ? Capsule->Item->DisplayName : FText::GetEmpty();
}

FText UBRCapsuleView::GetNote() const
{
	if (bExamining) { const ABRInspectable* A = Chosen(); return A && A->Item ? A->Item->Description : FText::GetEmpty(); }
	return !IsLidOpen() && Capsule.IsValid() && Capsule->Item ? Capsule->Item->Description : FText::GetEmpty();
}

FText UBRCapsuleView::GetKeys() const
{
	FString T;
	if (bConfirming) return LOCTEXT("ConfirmKeys", "[E] Yes, do it     [Q] No, go back");
	if (bDeciding) return LOCTEXT("DecideKeys", "[Wheel / W S] Choose     [E] Select     [Q] Not yet");
	if (bExamining)
	{
		const ABRInspectable* A = Chosen();
		const bool bTake = A && A->Item && A->Item->bCollectible;
		T = bTake ? TEXT("[E] Take     ") : TEXT("[E] Put back     ");
		if (A && A->Item && A->Item->Actions.Num()) T += TEXT("[F] ") + A->Item->Actions[0].Verb.ToString() + TEXT("     ");
		if (bTake) T += TEXT("[Q] Put back     ");
		T += TEXT("[Mouse] Rotate     [Wheel] Zoom");
	}
	else if (!IsLidOpen()) T = TEXT("[E] Open the lid     [Mouse] Rotate     [Q] Leave");
	else
	{
		T = TEXT("[Wheel / W S] Choose     ");
		if (Selected == Entries.Num()) T += TEXT("[E] Close the lid     "); else if (Selected >= 0) T += TEXT("[E] Examine     ");
		if (Capsule->DecisionDialogue) T += TEXT("[F] Decide what to do with it     ");
		T += TEXT("[Q] Leave");
	}
	return FText::FromString(T);
}

#undef LOCTEXT_NAMESPACE
