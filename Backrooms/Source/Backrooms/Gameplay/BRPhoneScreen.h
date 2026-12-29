// Screen of the 2012 phone (240x320 style, drawn at 480x640 into a render target).
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ABRPlayerSystems;
class SVerticalBox;
struct FBRPhoneReply;

class SBRPhoneScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBRPhoneScreen) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABRPlayerSystems>, Systems)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);

	void Open();
	void Move(int32 Delta);
	void Select();
	/** False when there is nowhere to go back to: the phone is put away */
	bool Back();
	/** Rebuilds the page */
	void Refresh();
	FString GetPageName() const;

private:
	enum class EPage : uint8 { Home, List, Thread, Reply };
	TArray<const FBRPhoneReply*> AvailableReplies() const;
	TWeakObjectPtr<ABRPlayerSystems> S;
	EPage Page = EPage::Home;
	FName Thread;
	int32 Cursor = 0;
};
