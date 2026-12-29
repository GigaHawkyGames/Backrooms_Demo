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
	Capsule.Reset(); bExamining = false; Selected = -1;
}

void UBRCapsuleView::Primary()
{
	if (!Capsule.IsValid() || GetWorld()->GetTimeSeconds() < Ready) return; // the previous movement has to end first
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
	if (!Capsule.IsValid() || !Systems.IsValid() || GetWorld()->GetTimeSeconds() < Ready) return;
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
	if (IsLidOpen() && Capsule->DecisionDialogue)
	{
		ABRTimeCapsule* C = Capsule.Get(); ABRPlayerSystems* P = Systems.Get();
		P->ReturnToGame();
		if (!P->Dialogue->IsPlaying()) P->Dialogue->Play(C->DecisionDialogue, nullptr);
	}
}

bool UBRCapsuleView::Back()
{
	if (!bExamining) return false;
	if (GetWorld()->GetTimeSeconds() < Ready) return true;
	bExamining = false; Ready = GetWorld()->GetTimeSeconds() + 0.35;
	if (Systems.IsValid() && Chosen()) Systems->PlayItemSound(Chosen()->Item, false);
	return true;
}

void UBRCapsuleView::Choose(int32 Step)
{
	if (bExamining || !IsLidOpen()) return;
	const int32 N = Entries.Num() + 1;
	int32 I = Selected < 0 ? (Step > 0 ? -1 : 0) : Selected;
	for (int32 k = 0; k < N; ++k) { I = (I + Step + N) % N; if (Usable(I)) { Selected = I; return; } }
}

void UBRCapsuleView::Zoom(float D) { if (bExamining) ItemZoom = FMath::Clamp(ItemZoom + 0.12f * FMath::Sign(D), 0.7f, 1.7f); else Choose(D > 0 ? -1 : 1); }

void UBRCapsuleView::Look(const FVector2D& D)
{
	const float K = 0.03f;
	if (bExamining) { Spin = FQuat(FVector::UpVector, -D.X * K) * FQuat(FVector::RightVector, -D.Y * K) * Spin; Spin.Normalize(); }
	else { Tilt.X = FMath::Clamp(Tilt.X - D.X * 1.6, -70.0, 70.0); Tilt.Y = FMath::Clamp(Tilt.Y - D.Y * 1.1, -26.0, 22.0); }
}

void UBRCapsuleView::Update(float Tan, float Dt)
{
	if (!Tin || !Capsule.IsValid()) return;
	const bool bOpen = IsLidOpen();
	Enter = FMath::FInterpTo(Enter, 1.f, Dt, 7.f);
	Side = FMath::FInterpTo(Side, bExamining ? 1.f : 0.f, Dt, 6.f);
	LidAlpha = FMath::FInterpConstantTo(LidAlpha, bOpen ? 1.f : 0.f, Dt, 1.35f);
	TiltNow = FMath::Vector2DInterpTo(TiltNow, Tilt, Dt, 10.f);
	SpinNow = FMath::QInterpTo(SpinNow, Spin, Dt, 14.f);
	const float L = FMath::SmoothStep(0.f, 1.f, LidAlpha), D = GetDepth();
	// closed: seen from the front; open: from above, so that the inside shows. It slides to the left while one thing is being examined.
	const FVector At(D + 10.f * (1.f - Enter), FMath::Lerp(0.f, -0.47f * Tan * D, Side), FMath::Lerp(-2.5f, -4.f, L) - 9.f * (1.f - Enter));
	const float Pitch = FMath::Lerp(24.f, 50.f, L) + TiltNow.Y;
	Tin->SetRelativeLocationAndRotation(At, (FRotator(Pitch, 0, 0).Quaternion() * FRotator(0, TiltNow.X + 90.f, 0).Quaternion()).GetNormalized());
	Tin->SetRelativeScale3D(FVector(FMath::Lerp(1.f, 0.78f, Side) * 0.92f));
	FTransform K; K.Blend(Capsule->LidClosed, Capsule->LidOpen, L);
	K.AddToTranslation(FVector(0, 0, FMath::Sin(L * PI) * 7.f));
	Lid->SetRelativeTransform(K);
	const FTransform TinT = Tin->GetRelativeTransform();
	for (int32 i = 0; i < Entries.Num(); ++i)
	{
		FEntry& E = Entries[i];
		if (!E.Pivot.IsValid()) continue;
		const bool bSel = i == Selected && bOpen;
		E.Lift = FMath::FInterpTo(E.Lift, bSel && !bExamining ? 1.f : 0.f, Dt, 9.f);
		E.Out = FMath::FInterpTo(E.Out, bSel && bExamining ? 1.f : 0.f, Dt, 7.f);
		if (!bSel && E.Out < 0.02f) E.Out = 0.f;
		// inside the box, a little higher when it is the one selected
		FTransform In = E.Inside; In.AddToTranslation(FVector(0, 0, 1.5f * E.Lift));
		In = In * TinT;
		const float Scale = D * Tan * (9.f / 16.f) * 0.5f * ItemZoom / E.Radius;
		const FTransform Shown = FTransform(-E.Center) * FTransform(SpinNow, FVector(D - 2.f, 0.40f * Tan * D, 1.f), FVector(FMath::Min(Scale, 3.2f)));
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
		T = TEXT("[Wheel] Choose     ");
		if (Selected == Entries.Num()) T += TEXT("[E] Close the lid     "); else if (Selected >= 0) T += TEXT("[E] Examine     ");
		if (Capsule->DecisionDialogue) T += TEXT("[F] Decide what to do     ");
		T += TEXT("[Q] Leave");
	}
	return FText::FromString(T);
}

#undef LOCTEXT_NAMESPACE
