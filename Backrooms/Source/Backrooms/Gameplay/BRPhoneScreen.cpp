#include "BRPhoneScreen.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "BackroomsPhone"

namespace BRPhone
{
	static const FLinearColor Bar(0.02f, 0.07f, 0.16f), Paper(0.80f, 0.84f, 0.88f), Ink(0.01f, 0.015f, 0.03f), Sel(0.04f, 0.22f, 0.52f), Mine(0.55f, 0.74f, 0.50f), Theirs(0.95f, 0.95f, 0.93f);
	static TSharedRef<STextBlock> Text(const FText& T, int32 Size, FLinearColor C, const TCHAR* Face = TEXT("Regular"), float Wrap = 0.f)
	{
		return SNew(STextBlock).Text(T).Font(FCoreStyle::GetDefaultFontStyle(Face, Size)).ColorAndOpacity(C).WrapTextAt(Wrap);
	}
	static TSharedRef<SBorder> Panel(FLinearColor C, FMargin Pad, TSharedRef<SWidget> Content)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(C).Padding(Pad)[Content];
	}
}

void SBRPhoneScreen::Construct(const FArguments& Args) { S = Args._Systems; Refresh(); }

FString SBRPhoneScreen::GetPageName() const
{
	return Page == EPage::Home ? TEXT("Home") : Page == EPage::List ? TEXT("List") : Page == EPage::Reply ? TEXT("Reply:") + Thread.ToString() : Thread.ToString();
}

TArray<const FBRPhoneReply*> SBRPhoneScreen::AvailableReplies() const
{
	TArray<const FBRPhoneReply*> Out;
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
	if (N && N->GetPhoneData()) for (const FBRPhoneThread& T : N->GetPhoneData()->Threads) if (T.Id == Thread)
		for (const FBRPhoneReply& R : T.Replies)
			if (N->GetFlag(FName(*(TEXT("Reply.") + R.Id.ToString()))) == 0 && N->CheckConditions(R.Conditions)) Out.Add(&R);
	return Out;
}

void SBRPhoneScreen::Open() { Page = EPage::Home; Cursor = 0; Refresh(); }

void SBRPhoneScreen::Move(int32 Delta)
{
	const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
	const int32 Count = Page == EPage::List && N && N->GetPhoneData() ? N->GetPhoneData()->Threads.Num() : Page == EPage::Reply ? AvailableReplies().Num() : 0;
	if (Count > 0) Cursor = (Cursor + Delta + Count) % Count;
	Refresh();
}

void SBRPhoneScreen::Select()
{
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
	if (!N || !N->GetPhoneData()) return;
	if (Page == EPage::Home) { Page = EPage::List; Cursor = 0; }
	else if (Page == EPage::List)
	{
		if (N->GetPhoneData()->Threads.IsValidIndex(Cursor)) { Thread = N->GetPhoneData()->Threads[Cursor].Id; Page = EPage::Thread; }
	}
	else if (Page == EPage::Thread) { if (AvailableReplies().Num() > 0) { Page = EPage::Reply; Cursor = 0; } }
	else
	{
		const TArray<const FBRPhoneReply*> R = AvailableReplies();
		Page = EPage::Thread;
		if (R.IsValidIndex(Cursor)) N->SendReply(Thread, *R[Cursor]);
	}
	Refresh();
}

bool SBRPhoneScreen::Back()
{
	if (Page == EPage::Home) return false;
	if (Page == EPage::Reply) Page = EPage::Thread;
	else if (Page == EPage::Thread)
	{
		Page = EPage::List; Cursor = 0;
		const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
		if (N && N->GetPhoneData()) Cursor = FMath::Max(0, N->GetPhoneData()->Threads.IndexOfByPredicate([this](const FBRPhoneThread& T) { return T.Id == Thread; }));
	}
	else Page = EPage::Home;
	Refresh();
	return true;
}

void SBRPhoneScreen::Refresh()
{
	using namespace BRPhone;
	UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	FText Title = LOCTEXT("Messages", "Messages"), Left = LOCTEXT("Select", "Select"), Right = LOCTEXT("Back", "Back");
	FLinearColor Background = Paper;
	const auto Clock = [this](const TCHAR* Format) { return TAttribute<FText>::CreateLambda([this, Format] { const UBRNarrativeSubsystem* K = UBRNarrativeSubsystem::Get(S.Get()); return K ? FText::FromString(K->GetPhoneTime().ToString(Format)) : FText::GetEmpty(); }); };
	const auto ContactOf = [N](FName Id) { if (N && N->GetPhoneData()) for (const FBRPhoneThread& T : N->GetPhoneData()->Threads) if (T.Id == Id) return T.Contact; return FText::GetEmpty(); };

	if (N && Page == EPage::Home)
	{
		Background = FLinearColor(0.03f, 0.10f, 0.17f);
		const int32 Unread = N->CountUnread(NAME_None);
		static const TCHAR* Days[] = { TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday"), TEXT("Sunday") };
		static const TCHAR* Months[] = { TEXT("January"), TEXT("February"), TEXT("March"), TEXT("April"), TEXT("May"), TEXT("June"), TEXT("July"), TEXT("August"), TEXT("September"), TEXT("October"), TEXT("November"), TEXT("December") };
		const FDateTime D = N->GetPhoneTime();
		Title = FText::GetEmpty(); Left = LOCTEXT("Messages", "Messages"); Right = LOCTEXT("Close", "Close");
		Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 70, 0, 0)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Light", 74)).ColorAndOpacity(FLinearColor::White).Text(Clock(TEXT("%H:%M")))];
		Body->AddSlot().AutoHeight().HAlign(HAlign_Center)[Text(FText::FromString(FString::Printf(TEXT("%s, %d %s %d"), Days[int32(D.GetDayOfWeek())], D.GetDay(), Months[D.GetMonth() - 1], D.GetYear())), 19, FLinearColor(0.8f, 0.88f, 0.95f))];
		Body->AddSlot().AutoHeight().Padding(30, 100, 30, 0)
		[
			Panel(Unread ? Sel : FLinearColor(0.02f, 0.06f, 0.11f), FMargin(18, 14), Text(Unread == 0 ? LOCTEXT("NoNew", "No new messages") : FText::Format(LOCTEXT("New", "{0} new {0}|plural(one=message,other=messages)"), Unread), 21, FLinearColor::White, Unread ? TEXT("Bold") : TEXT("Regular")))
		];
	}
	else if (N && Page == EPage::List && N->GetPhoneData())
	{
		int32 i = 0;
		for (const FBRPhoneThread& T : N->GetPhoneData()->Threads)
		{
			FText Last, When;
			for (const FBRPhoneMessage& M : N->GetMessages()) if (M.Thread == T.Id) { Last = M.Text; When = M.Time; }
			FString Preview = Last.ToString();
			if (Preview.Len() > 30) Preview = Preview.Left(29) + TEXT("...");
			const int32 Unread = N->CountUnread(T.Id);
			const bool bSel = i++ == Cursor;
			const FLinearColor C = bSel ? FLinearColor::White : Ink;
			Body->AddSlot().AutoHeight().Padding(0, 0, 0, 2)
			[
				Panel(bSel ? Sel : Theirs, FMargin(16, 12), SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1)[Text(Unread ? FText::Format(LOCTEXT("ContactN", "{0} ({1})"), T.Contact, Unread) : T.Contact, 23, C, Unread ? TEXT("Bold") : TEXT("Regular"))]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Text(When, 16, C)]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[Text(FText::FromString(Preview), 16, C, Unread ? TEXT("Bold") : TEXT("Regular"))])
			];
		}
	}
	else if (N && Page == EPage::Thread)
	{
		N->MarkRead(Thread);
		Title = ContactOf(Thread);
		Left = AvailableReplies().Num() > 0 ? LOCTEXT("Reply", "Reply") : FText::GetEmpty();
		TArray<const FBRPhoneMessage*> Mine2;
		for (const FBRPhoneMessage& M : N->GetMessages()) if (M.Thread == Thread) Mine2.Add(&M);
		// newest at the bottom; older ones leave through the top
		Body->AddSlot().FillHeight(1)[SNew(SSpacer)];
		for (int32 i = FMath::Max(0, Mine2.Num() - 5); i < Mine2.Num(); ++i)
		{
			const FBRPhoneMessage& M = *Mine2[i];
			Body->AddSlot().AutoHeight().HAlign(M.bFromPlayer ? HAlign_Right : HAlign_Left).Padding(M.bFromPlayer ? FMargin(60, 5, 12, 5) : FMargin(12, 5, 60, 5))
			[
				Panel(M.bFromPlayer ? Mine : Theirs, FMargin(12, 8), SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[Text(M.Text, 18, Ink, TEXT("Regular"), 360.f)]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[Text(M.Time, 13, FLinearColor(0.18f, 0.2f, 0.24f))])
			];
		}
	}
	else if (N && Page == EPage::Reply)
	{
		Title = FText::Format(LOCTEXT("To", "To: {0}"), ContactOf(Thread)); Left = LOCTEXT("Send", "Send");
		int32 i = 0;
		for (const FBRPhoneReply* R : AvailableReplies())
		{
			const bool bSel = i++ == Cursor;
			Body->AddSlot().AutoHeight().Padding(0, 0, 0, 2)[Panel(bSel ? Sel : Theirs, FMargin(16, 14), Text(R->Text, 20, bSel ? FLinearColor::White : Ink, TEXT("Regular"), 440.f))];
		}
	}

	ChildSlot
	[
		SNew(SBox).WidthOverride(480).HeightOverride(640)
		[
			Panel(Background, FMargin(0), SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					Panel(Bar, FMargin(12, 5), SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1)[Text(LOCTEXT("Operator", "|||  MOBILE"), 14, FLinearColor(0.75f, 0.85f, 0.95f))]
						+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14)).ColorAndOpacity(FLinearColor::White).Text(Clock(TEXT("%H:%M")))]
						// battery: only the drawing, it does not run out
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.75f, 0.8f, 0.85f)).Padding(1.5f)
							[
								SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.01f, 0.02f, 0.03f)).Padding(1.5f)
								[SNew(SBox).WidthOverride(22).HeightOverride(9)
									[SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(0.72f)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.35f, 0.8f, 0.2f))] + SHorizontalBox::Slot().FillWidth(0.28f)]]
							]]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(3).HeightOverride(7)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(FLinearColor(0.75f, 0.8f, 0.85f))]]
						])
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).Visibility(Title.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)[Panel(FLinearColor(0.05f, 0.15f, 0.30f), FMargin(14, 8), Text(Title, 22, FLinearColor::White, TEXT("Bold")))]
				]
				+ SVerticalBox::Slot().FillHeight(1)[SNew(SBox).Clipping(EWidgetClipping::ClipToBounds)[Body]]
				+ SVerticalBox::Slot().AutoHeight()
				[
					Panel(Bar, FMargin(14, 7), SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1)[Text(Left.IsEmpty() ? Left : FText::Format(LOCTEXT("KeyE", "[E] {0}"), Left), 17, FLinearColor::White, TEXT("Bold"))]
						+ SHorizontalBox::Slot().AutoWidth()[Text(FText::Format(LOCTEXT("KeyQ", "[Q] {0}"), Right), 17, FLinearColor::White, TEXT("Bold"))])
				])
		]
	];
}

#undef LOCTEXT_NAMESPACE
