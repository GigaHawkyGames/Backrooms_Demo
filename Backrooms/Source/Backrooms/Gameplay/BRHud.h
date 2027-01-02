// Whole HUD of the gameplay systems. Reads ABRPlayerSystems, stores nothing.
#pragma once

#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class ABRPlayerSystems;
class UTexture2D;

/** On-screen display of the camcorder. The same drawing is used full screen and on its small screen (bSmall: larger letters, no keys). */
class SBRViewfinder : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBRViewfinder) : _bSmall(false) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABRPlayerSystems>, Systems)
		SLATE_ARGUMENT(bool, bSmall)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args) { S = Args._Systems; bSmall = Args._bSmall; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 100); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
private:
	TWeakObjectPtr<ABRPlayerSystems> S;
	bool bSmall = false;
};

class SBRHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBRHud) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABRPlayerSystems>, Systems)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	/** Scale so that the layout made for 1080 lines looks the same at any resolution */
	static float ScaleFor(const SWidget& Root);

private:
	TSharedRef<SWidget> MakeObjectives();
	TSharedRef<SWidget> MakeInspect();
	TSharedRef<SWidget> MakeDialogue();
	TSharedRef<SWidget> MakeDecision();
	TWeakObjectPtr<ABRPlayerSystems> S;
	TStrongObjectPtr<UTexture2D> Hole;
	FSlateBrush HoleBrush;
};
