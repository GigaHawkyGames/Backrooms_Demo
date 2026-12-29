// The time capsule held in front of the player: open the lid, choose one thing, look at it beside the box, put it back. Only runs in the mode Capsule.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "BRCapsuleView.generated.h"

class ABRPlayerSystems;
class ABRTimeCapsule;
class ABRInspectable;
class UStaticMeshComponent;

UCLASS()
class BACKROOMS_API UBRCapsuleView : public USceneComponent
{
	GENERATED_BODY()
public:
	void Begin(ABRPlayerSystems* Systems, ABRTimeCapsule* Capsule);
	void End();
	/** Keys. Back returns false when there is nothing else to close: leave */
	void Primary();
	void Secondary();
	bool Back();
	void Choose(int32 Step);
	void Zoom(float Direction);
	void Look(const FVector2D& Delta);
	void Update(float HalfWidth, float DeltaSeconds);

	FText GetTitle() const;
	FText GetNote() const;
	FText GetKeys() const;
	/** -1 = nothing, 0..n-1 = thing inside, n = the lid */
	UFUNCTION(BlueprintPure, Category="Capsule") int32 GetSelected() const { return Selected; }
	UFUNCTION(BlueprintPure, Category="Capsule") bool IsExamining() const { return bExamining; }
	UFUNCTION(BlueprintPure, Category="Capsule") bool IsLidOpen() const;
	/** Distance used to leave the background out of focus */
	float GetDepth() const { return 34.f; }

private:
	struct FEntry { TWeakObjectPtr<ABRInspectable> Actor; TWeakObjectPtr<USceneComponent> Pivot; TArray<UStaticMeshComponent*> Meshes; FTransform Inside; FVector Center; float Radius = 3.f; float Out = 0.f, Lift = 0.f; };
	ABRInspectable* Chosen() const;
	bool Usable(int32 Index) const;

	UPROPERTY(Transient) TObjectPtr<USceneComponent> Tin;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Box;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Lid;
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> Owned;
	TWeakObjectPtr<ABRPlayerSystems> Systems;
	TWeakObjectPtr<ABRTimeCapsule> Capsule;
	TArray<FEntry> Entries;
	int32 Selected = -1;
	bool bExamining = false;
	float LidAlpha = 0.f, Side = 0.f, Enter = 0.f, ItemZoom = 1.f;
	FVector2D Tilt = FVector2D::ZeroVector, TiltNow = FVector2D::ZeroVector;
	FQuat Spin = FQuat::Identity, SpinNow = FQuat::Identity;
	double Ready = 0.0;
};
