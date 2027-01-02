#include "BRDebugPanel.h"
#include "BREvents.h"
#include "BRHud.h"
#include "BRInteractiveActors.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "BRZones.h"
#include "EngineUtils.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> SBRDebugPanel::Button(const FString& Label, TFunction<void()> Action)
{
	return SNew(SBox).Padding(FMargin(0, 2))
	[
		SNew(SButton).IsFocusable(false).ContentPadding(FMargin(10, 4))
		.OnClicked_Lambda([Action] { Action(); return FReply::Handled(); })
		[SNew(STextBlock).Text(FText::FromString(Label)).Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))]
	];
}

FText SBRDebugPanel::Status() const
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
	if (!N) return FText::GetEmpty();
	FString T = TEXT("STORY VARIABLES\n");
	TArray<FName> Keys;
	N->GetFlags().GetKeys(Keys);
	Keys.Sort(FNameLexicalLess());
	for (const FName K : Keys) T += FString::Printf(TEXT("%s = %d\n"), *K.ToString(), N->GetFlag(K));
	T += TEXT("\nRUNNING SEQUENCES\n");
	for (TActorIterator<ABREventSequence> It(S->GetWorld()); It; ++It)
		if (It->IsRunning()) T += FString::Printf(TEXT("%s: step %d/%d, %.0f s\n"), *It->Label, It->GetActionIndex() + 1, It->Actions.Num(), It->GetElapsed());
	if (const ABRZoneDirector* Z = ABRZoneDirector::Get(S.Get())) T += TEXT("\n") + Z->Describe();
	T += TEXT("\nOBJECT STATES\n");
	Keys.Reset();
	N->GetObjectStates().GetKeys(Keys);
	Keys.Sort(FNameLexicalLess());
	for (const FName K : Keys) { FString Short = K.ToString(); Short.Split(TEXT("."), nullptr, &Short); T += FString::Printf(TEXT("%s = %d\n"), *Short, N->GetObjectStates()[K]); }
	return FText::FromString(T);
}

void SBRDebugPanel::Rebuild()
{
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
	if (!N) return;
	Objectives->ClearChildren(); Events->ClearChildren();
	for (const FBRObjective& O : N->GetObjectives())
	{
		const FName Id = O.Id;
		const FString Title = O.Title.ToString();
		Objectives->AddSlot().AutoHeight()
		[
			SNew(SBox).Padding(FMargin(0, 2))
			[
				SNew(SButton).IsFocusable(false).ContentPadding(FMargin(10, 4))
				.ToolTipText(FText::FromString(TEXT("Click: inactive > active > completed")))
				.OnClicked_Lambda([this, Id]
				{
					if (UBRNarrativeSubsystem* K = UBRNarrativeSubsystem::Get(S.Get()))
					{
						const int32 V = K->GetFlag(UBRNarrativeSubsystem::ObjectiveFlag(Id));
						if (V == 0) K->ActivateObjective(Id); else if (V == 1) K->CompleteObjective(Id); else K->SetFlag(UBRNarrativeSubsystem::ObjectiveFlag(Id), 0);
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 11)).Text_Lambda([this, Id, Title]
					{
						const UBRNarrativeSubsystem* K = UBRNarrativeSubsystem::Get(S.Get());
						const int32 V = K ? K->GetFlag(UBRNarrativeSubsystem::ObjectiveFlag(Id)) : 0;
						return FText::FromString((V == 0 ? TEXT("[inactive]  ") : V == 1 ? TEXT("[active]  ") : TEXT("[COMPLETED]  ")) + Title);
					})
				]
			]
		];
	}
	TArray<ABREventSequence*> All;
	for (TActorIterator<ABREventSequence> It(S->GetWorld()); It; ++It) All.Add(*It);
	All.Sort([](const ABREventSequence& A, const ABREventSequence& B) { return A.Label < B.Label; });
	for (ABREventSequence* Q : All)
	{
		TWeakObjectPtr<ABREventSequence> W = Q;
		Events->AddSlot().AutoHeight()[Button(Q->Label.IsEmpty() ? Q->GetName() : Q->Label, [this, W] { if (S.IsValid()) S->ReturnToGame(); if (W.IsValid()) W->Run(true); })];
	}
}

void SBRDebugPanel::Construct(const FArguments& Args)
{
	S = Args._Systems;
	const auto Header = [](const TCHAR* T) { return SNew(STextBlock).Text(FText::FromString(T)).Font(FCoreStyle::GetDefaultFontStyle("Bold", 12)).ColorAndOpacity(FLinearColor(0.9f, 0.75f, 0.4f)); };
	const auto Story = [this] { return UBRNarrativeSubsystem::Get(S.Get()); };
	ChildSlot
	[
		SNew(SDPIScaler).DPIScale_Lambda([this] { return SBRHud::ScaleFor(*this); })
		[
			SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(24)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.01f, 0.01f, 0.012f, 0.9f)).Padding(18)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[
						SNew(SBox).WidthOverride(330)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()[Header(TEXT("TESTS  (F6 closes)"))]
							+ SScrollBox::Slot()[Button(TEXT("Restart all tests"), [this] { if (S.IsValid()) S->RestartTests(false); })]
							+ SScrollBox::Slot()[Button(TEXT("Reset objects only (keeps story variables)"), [this] { if (S.IsValid()) S->RestartTests(true); })]
							+ SScrollBox::Slot()[SNew(SBox).Visibility_Lambda([] { return UBRNarrativeSubsystem::CanSave() ? EVisibility::Visible : EVisibility::Collapsed; })[Button(TEXT("Save state"), [this, Story] { if (Story()) { const bool b = Story()->SaveState(TEXT("GameplayTest")); S->ShowHint(FText::FromString(b ? TEXT("State saved") : TEXT("Save failed"))); } })]]
							+ SScrollBox::Slot()[SNew(SBox).Visibility_Lambda([] { return UBRNarrativeSubsystem::CanSave() ? EVisibility::Visible : EVisibility::Collapsed; })[Button(TEXT("Load state"), [this, Story] { if (Story()) { const bool b = Story()->LoadState(TEXT("GameplayTest")); S->ShowHint(FText::FromString(b ? TEXT("State restored") : TEXT("No saved state"))); } })]]
							+ SScrollBox::Slot()[Button(TEXT("Skip current wait (60 s timer...)"), [this] { for (TActorIterator<ABREventSequence> It(S->GetWorld()); It; ++It) It->SkipWait(); })]
							+ SScrollBox::Slot()[Button(TEXT("Complete all the morning activities"), [Story] { if (Story()) for (const FBRObjective& O : TArray<FBRObjective>(Story()->GetObjectives())) if (O.bOptional) Story()->CompleteObjective(O.Id); })]
							+ SScrollBox::Slot().Padding(0, 12, 0, 0)[Header(TEXT("OBJECTIVES  (click changes the state)"))]
							+ SScrollBox::Slot()[SAssignNew(Objectives, SVerticalBox)]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 18, 0)
					[
						SNew(SBox).WidthOverride(330)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()[Header(TEXT("EVENTS  (click runs it now)"))]
							+ SScrollBox::Slot()[SAssignNew(Events, SVerticalBox)]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SBox).WidthOverride(360)
						[SNew(SScrollBox) + SScrollBox::Slot()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Mono", 10)).ColorAndOpacity(FLinearColor(0.85f, 0.88f, 0.85f)).Text_Lambda([this] { return Status(); })]]
					]
				]
			]
		]
	];
	Rebuild();
}
