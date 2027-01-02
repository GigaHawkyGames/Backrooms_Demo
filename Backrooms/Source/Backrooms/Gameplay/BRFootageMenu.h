// Menu of the recordings, drawn on the small screen of the camcorder (1600x900). Two lists: key moments (locked ones are a question mark) and the player's own.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
#include "BRFootage.h"

class SBRFootageMenu : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBRFootageMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABRPlayerSystems>, Systems)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args) { S = Args._Systems; }
	/** Goes straight to one recording, or to the list */
	void Open(const FBRClipPtr& Clip);
	void Move(int32 X, int32 Y);
	void Select();
	void SwitchList();
	/** False when there is nowhere to go back to: the camcorder is lowered */
	bool Back();
	/** 0..1 while the camcorder starts to play */
	float Boot = 1.f;
	/** "Moments:<cursor>", "Own:<cursor>" or "Clip:<title>", for tests */
	FString GetPage() const;

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1600, 900); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;

private:
	int32 Count() const;
	FBRClipPtr At(int32 Index) const;
	TWeakObjectPtr<ABRPlayerSystems> S;
	bool bOwn = false, bClip = false;
	int32 Cursor = 0;
	/** The brushes have to live until the image is drawn */
	mutable FSlateBrush Pictures[7];
};
