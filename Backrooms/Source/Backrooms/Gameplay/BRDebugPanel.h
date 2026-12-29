// Test panel (F6). Only exists when ABRPlayerSystems::bDebugPanel is on.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ABRPlayerSystems;
class SVerticalBox;

class SBRDebugPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBRDebugPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABRPlayerSystems>, Systems)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);

private:
	TSharedRef<SWidget> Button(const FString& Label, TFunction<void()> Action);
	void Rebuild();
	FText Status() const;
	TWeakObjectPtr<ABRPlayerSystems> S;
	TSharedPtr<SVerticalBox> Objectives, Events;
};
