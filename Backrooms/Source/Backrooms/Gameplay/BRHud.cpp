#include "BRHud.h"
#include "BRCamcorder.h"
#include "BRCapsuleView.h"
#include "BRDialogueComponent.h"
#include "BRInteraction.h"
#include "BRNarrativeSubsystem.h"
#include "BRPlayerSystems.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Colors/SComplexGradient.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "Backrooms"

namespace BRUi
{
	static FSlateFontInfo Font(int32 Size, const TCHAR* Face = TEXT("Regular")) { return FCoreStyle::GetDefaultFontStyle(Face, Size); }
	static const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("GenericWhiteBox"); }
	static TSharedRef<STextBlock> Label(TAttribute<FText> Text, int32 Size, TAttribute<FSlateColor> Color = FSlateColor(FLinearColor(0.92f, 0.92f, 0.9f)), const TCHAR* Face = TEXT("Regular"))
	{
		return SNew(STextBlock).Text(Text).Font(Font(Size, Face)).ColorAndOpacity(Color).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f));
	}
	/** Faint dark plate, so that the text reads on bright walls too */
	static TSharedRef<SWidget> Plate(TSharedRef<SWidget> Content)
	{
		return SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.38f)).Padding(FMargin(12, 5))[Content];
	}
}

int32 SBRViewfinder::OnPaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	const UBRCamcorderComponent* Cam = S.IsValid() ? S->Camcorder.Get() : nullptr;
	if (!Cam) return Layer;
	const FVector2D Z = G.GetLocalSize();
	const float K = bSmall ? 1.75f : 1.f, M = bSmall ? 34.f : 74.f; // size of the letters, margin
	const FLinearColor White(0.93f, 0.94f, 0.92f, 0.9f), Dark(0, 0, 0, 0.55f), Red(0.85f, 0.03f, 0.02f, 1.f);
	const FSlateBrush* Box = BRUi::White();
	const auto Line = [&](FVector2D A, FVector2D B, const FLinearColor& C, float W = 2.f) { FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), TArray<FVector2D>{ A, B }, ESlateDrawEffect::None, C, true, W); };
	const auto Rect = [&](FVector2D P, FVector2D Size, const FLinearColor& C, int32 Up = 2) { FSlateDrawElement::MakeBox(Out, Layer + Up, G.ToPaintGeometry(Size, FSlateLayoutTransform(P)), Box, ESlateDrawEffect::None, C); };
	const auto Text = [&](const FString& T, FVector2D P, int32 Size, const FLinearColor& C, float Align = 0.f, const TCHAR* Face = TEXT("Regular"))
	{
		const FSlateFontInfo F = BRUi::Font(FMath::RoundToInt(Size * K), Face);
		// width by the average digit is enough for short labels
		const FVector2D W = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, F);
		const FVector2D At = P - FVector2D(W.X * Align, 0);
		FSlateDrawElement::MakeText(Out, Layer + 1, G.ToPaintGeometry(W, FSlateLayoutTransform(At + FVector2D(1.5f, 1.5f))), T, F, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.7f * C.A));
		FSlateDrawElement::MakeText(Out, Layer + 2, G.ToPaintGeometry(W, FSlateLayoutTransform(At)), T, F, ESlateDrawEffect::None, C);
		return W.X;
	};
	// --- state and counter
	const bool bRec = Cam->IsRecording();
	const int32 Sec = int32(Cam->GetRecordTime());
	if (bRec)
	{
		if (FMath::Fmod(Cam->GetRecordTime(), 1.2f) < 0.75f) Text(TEXT("\u25CF"), FVector2D(M, M - 5 * K), 21, Red);
		Text(TEXT("REC"), FVector2D(M + 27 * K, M), 17, White, 0.f, TEXT("Bold"));
	}
	else Text(TEXT("STBY"), FVector2D(M, M), 17, White, 0.f, TEXT("Bold"));
	Text(FString::Printf(TEXT("%d:%02d:%02d"), Sec / 3600, Sec / 60 % 60, Sec % 60), FVector2D(M + 92 * K, M), 17, White);
	// --- battery (always the same: it does not run out) and quality
	const FVector2D B(Z.X - M - 40 * K, M + 4 * K), Size(36 * K, 17 * K);
	Line(B, B + FVector2D(Size.X, 0), White); Line(B + FVector2D(Size.X, 0), B + Size, White); Line(B + Size, B + FVector2D(0, Size.Y), White); Line(B + FVector2D(0, Size.Y), B, White);
	Rect(B + FVector2D(Size.X, Size.Y * 0.28f), FVector2D(3 * K, Size.Y * 0.44f), White);
	for (int32 i = 0; i < 3; ++i) Rect(B + FVector2D((4 + i * 10.f) * K, 4 * K), FVector2D(8 * K, Size.Y - 8 * K), White);
	Text(TEXT("95 min"), B + FVector2D(-10 * K, -1 * K), 13, White, 1.f);
	Text(TEXT("HD  16:9"), FVector2D(Z.X - M, M + 30 * K), 12, FLinearColor(0.93f, 0.94f, 0.92f, 0.7f), 1.f);
	// --- night view
	if (Cam->IsNight())
	{
		const FVector2D C(M, M + 32 * K);
		Text(TEXT("NIGHT"), C + FVector2D(8 * K, 1 * K), 12, White, 0.f, TEXT("Bold"));
		const FVector2D E = C + FVector2D(66 * K, 22 * K);
		Line(C, FVector2D(E.X, C.Y), White, 1.5f); Line(FVector2D(E.X, C.Y), E, White, 1.5f); Line(E, FVector2D(C.X, E.Y), White, 1.5f); Line(FVector2D(C.X, E.Y), C, White, 1.5f);
	}
	// --- date
	if (const UBRNarrativeSubsystem* Story = UBRNarrativeSubsystem::Get(S.Get()))
	{
		static const TCHAR* Months[] = { TEXT("JAN"), TEXT("FEB"), TEXT("MAR"), TEXT("APR"), TEXT("MAY"), TEXT("JUN"), TEXT("JUL"), TEXT("AUG"), TEXT("SEP"), TEXT("OCT"), TEXT("NOV"), TEXT("DEC") };
		const FDateTime D = Story->GetPhoneTime();
		Text(FString::Printf(TEXT("%d %s %d"), D.GetDay(), Months[D.GetMonth() - 1], D.GetYear()), FVector2D(M, Z.Y - M - 42 * K), 13, White);
		Text(FString::Printf(TEXT("%02d:%02d"), D.GetHour(), D.GetMinute()), FVector2D(M, Z.Y - M - 20 * K), 13, White);
	}
	// --- zoom, only while it is used
	if (const float A = Cam->GetZoomBar(); A > 0.f)
	{
		const float W = 190 * K, X = Z.X - M - W - 22 * K, Y = Z.Y - M - 11 * K;
		FLinearColor C = White; C.A *= A;
		Text(TEXT("W"), FVector2D(X - 8 * K, Y - 10 * K), 13, C, 1.f); Text(TEXT("T"), FVector2D(X + W + 8 * K, Y - 10 * K), 13, C);
		Line(FVector2D(X, Y), FVector2D(X + W, Y), C); Line(FVector2D(X, Y - 5 * K), FVector2D(X, Y + 5 * K), C); Line(FVector2D(X + W, Y - 5 * K), FVector2D(X + W, Y + 5 * K), C);
		const float P = FMath::Loge(Cam->GetZoom()) / FMath::Loge(Cam->MaxZoom);
		Rect(FVector2D(X + W * P - 3 * K, Y - 8 * K), FVector2D(6 * K, 16 * K), C);
		Text(FString::Printf(TEXT("%.0fx"), Cam->GetZoom() * 1.f), FVector2D(X + W * 0.5f, Y - 36 * K), 12, C, 0.5f);
	}
	if (bSmall) return Layer + 2;
	const FVector2D Mid = Z * 0.5f; const FLinearColor Soft(1, 1, 1, 0.35f);
	Line(Mid - FVector2D(11, 0), Mid + FVector2D(11, 0), Soft, 1.5f); Line(Mid - FVector2D(0, 11), Mid + FVector2D(0, 11), Soft, 1.5f);
	return Layer + 2;
}

float SBRHud::ScaleFor(const SWidget& Root)
{
	// local size: the game layer already applies the project's own UI scale
	const float Y = Root.GetTickSpaceGeometry().GetLocalSize().Y;
	return Y < 1.f ? 1.f : FMath::Clamp(Y / 1080.f, 0.4f, 4.f);
}

TSharedRef<SWidget> SBRHud::MakeObjectives()
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[BRUi::Label(LOCTEXT("Objectives", "OBJECTIVES"), 13, FSlateColor(FLinearColor(0.75f, 0.72f, 0.62f)), TEXT("Bold"))];
	// fixed rows; each one shows the n-th visible objective
	const auto Nth = [this](int32 Row) -> const FBRObjective*
	{
		const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
		if (!N) return nullptr;
		for (int32 Pass = 0; Pass < 2; ++Pass) for (const FBRObjective& O : N->GetObjectives())
			if (O.bOptional == (Pass == 1) && N->GetFlag(UBRNarrativeSubsystem::ObjectiveFlag(O.Id)) > 0 && Row-- == 0) return &O;
		return nullptr;
	};
	for (int32 Row = 0; Row < 10; ++Row)
	{
		Box->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(STextBlock).Font(BRUi::Font(15)).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f))
			.Visibility_Lambda([Nth, Row] { return Nth(Row) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.ColorAndOpacity_Lambda([this, Nth, Row]
			{
				const FBRObjective* O = Nth(Row);
				const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
				return FSlateColor(O && N && N->IsObjectiveCompleted(O->Id) ? FLinearColor(0.55f, 0.55f, 0.55f) : FLinearColor(0.95f, 0.95f, 0.93f));
			})
			.Text_Lambda([this, Nth, Row]
			{
				const FBRObjective* O = Nth(Row);
				const UBRNarrativeSubsystem* N = UBRNarrativeSubsystem::Get(S.Get());
				if (!O || !N) return FText::GetEmpty();
				return FText::Format(LOCTEXT("ObjRow", "{0} {1}{2}"), FText::FromString(N->IsObjectiveCompleted(O->Id) ? TEXT("[x]") : TEXT("[  ]")), O->Title, O->bOptional ? LOCTEXT("Optional", "  (optional)") : FText::GetEmpty());
			})
		];
	}
	return Box;
}

TSharedRef<SWidget> SBRHud::MakeInspect()
{
	const auto Item = [this] { return S.IsValid() ? S->GetInspected() : nullptr; };
	return SNew(SOverlay)
	.Visibility_Lambda([Item] { return Item() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 105)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[BRUi::Label(TAttribute<FText>::CreateLambda([Item] { return Item() ? Item()->DisplayName : FText::GetEmpty(); }), 24, FSlateColor(FLinearColor::White), TEXT("Bold"))]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 18)
		[
			SNew(STextBlock).Font(BRUi::Font(15)).Justification(ETextJustify::Center).WrapTextAt(820.f).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f))
			.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.78f)).Text_Lambda([Item] { return Item() ? Item()->Description : FText::GetEmpty(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			BRUi::Label(TAttribute<FText>::CreateLambda([this, Item]
			{
				if (!Item()) return FText::GetEmpty();
				const FBRInspectAction* A = S->GetInspectAction();
				const bool bOwned = Item()->bCollectible && !S->HasInspectSource(); // already ours, only looking at it
				FString T = bOwned ? TEXT("[E] Put away") : Item()->bCollectible ? TEXT("[E] Take") : TEXT("[E] Put back");
				if (A) T += TEXT("     [F] ") + (S->IsReading() ? FString(TEXT("Stop reading")) : A->Verb.ToString());
				if (Item()->bCollectible && !bOwned) T += TEXT("     [Q] Put back");
				return FText::FromString(T + TEXT("     [Mouse] Rotate     [Wheel] Zoom"));
			}), 14)
		]
	]
	+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
	[
		SNew(SBorder).BorderImage(BRUi::White()).BorderBackgroundColor(FLinearColor(0.012f, 0.011f, 0.01f, 0.93f)).Padding(FMargin(46, 38))
		.Visibility_Lambda([this] { return S.IsValid() && S->IsReading() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[
			SNew(STextBlock).Font(BRUi::Font(19)).WrapTextAt(760.f).LineHeightPercentage(1.25f).ColorAndOpacity(FLinearColor(0.88f, 0.86f, 0.78f))
			.Text_Lambda([Item] { return Item() ? Item()->ReadText : FText::GetEmpty(); })
		]
	];
}

TSharedRef<SWidget> SBRHud::MakeDialogue()
{
	const auto D = [this]() -> const UBRDialogueComponent* { return S.IsValid() ? S->Dialogue.Get() : nullptr; };
	TSharedRef<SVerticalBox> Choices = SNew(SVerticalBox);
	for (int32 i = 0; i < 6; ++i)
	{
		Choices->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3)
		[
			SNew(SBorder).BorderImage(BRUi::White()).Padding(FMargin(18, 6))
			.Visibility_Lambda([D, i] { return D() && D()->IsChoosing() && D()->GetChoices().IsValidIndex(i) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.BorderBackgroundColor_Lambda([D, i] { return D() && D()->GetSelected() == i ? FLinearColor(0.42f, 0.37f, 0.22f, 0.9f) : FLinearColor(0, 0, 0, 0.55f); })
			[BRUi::Label(TAttribute<FText>::CreateLambda([D, i] { return D() && D()->GetChoices().IsValidIndex(i) ? D()->GetChoices()[i].Text : FText::GetEmpty(); }), 17)]
		];
	}
	return SNew(SVerticalBox)
	.Visibility_Lambda([this, D] { return D() && D()->HasSubtitle() && !S->GetInspected() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
	+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
	[
		SNew(SBorder).BorderImage(BRUi::White()).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.45f)).Padding(FMargin(20, 9))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Font(BRUi::Font(15, TEXT("Bold"))).ColorAndOpacity(FLinearColor(0.86f, 0.74f, 0.42f)).Text_Lambda([D] { return D() ? D()->GetSpeaker() : FText::GetEmpty(); })
				.Visibility_Lambda([D] { return D() && !D()->GetSpeaker().IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Justification(ETextJustify::Center).WrapTextAt(900.f).ColorAndOpacity(FLinearColor(0.95f, 0.95f, 0.93f))
				.Font_Lambda([D] { return BRUi::Font(20, D() && D()->GetSpeaker().IsEmpty() ? TEXT("Italic") : TEXT("Regular")); })
				.Text_Lambda([D] { return D() ? D()->GetText() : FText::GetEmpty(); })
			]
		]
	]
	+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 12, 0, 0)[Choices]
	+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)
	[
		SNew(SBox).Visibility_Lambda([D] { return D() && D()->IsChoosing() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		[BRUi::Label(LOCTEXT("ChoiceKeys", "[Wheel] Choose     [E] Answer"), 12)]
	];
}

void SBRHud::Construct(const FArguments& Args)
{
	S = Args._Systems;
	SetVisibility(EVisibility::HitTestInvisible);

	// round hole of the peephole, generated once
	const int32 N = 512;
	UTexture2D* T = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8);
	FColor* Px = static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
	for (int32 Y = 0; Y < N; ++Y) for (int32 X = 0; X < N; ++X)
	{
		const float R = FVector2D(X - N * 0.5f + 0.5f, Y - N * 0.5f + 0.5f).Size() / (N * 0.5f);
		Px[Y * N + X] = FColor(0, 0, 0, uint8(255 * FMath::SmoothStep(0.55f, 0.93f, R)));
	}
	T->GetPlatformData()->Mips[0].BulkData.Unlock();
	T->UpdateResource();
	Hole.Reset(T);
	HoleBrush.SetResourceObject(T);
	HoleBrush.ImageSize = FVector2D(N, N);

	const auto Show = [this](TFunction<bool(const ABRPlayerSystems&)> F)
	{
		return TAttribute<EVisibility>::CreateLambda([this, F] { return S.IsValid() && F(*S) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; });
	};
	const auto Tint = [this](TFunction<float(const ABRPlayerSystems&)> F, FLinearColor C)
	{
		return TAttribute<FSlateColor>::CreateLambda([this, F, C] { FLinearColor K = C; K.A *= S.IsValid() ? F(*S) : 0.f; return FSlateColor(K); });
	};
	const FSlateBrush* W = BRUi::White();

	ChildSlot
	[
		SNew(SDPIScaler).DPIScale_Lambda([this] { return ScaleFor(*this); })
		[
			SNew(SOverlay)
			// --- peephole
			+ SOverlay::Slot()
			[
				SNew(SHorizontalBox).Visibility(Show([](const ABRPlayerSystems& P) { return P.GetMode() == EBRMode::Peephole; }))
				+ SHorizontalBox::Slot().FillWidth(1)[SNew(SImage).Image(W).ColorAndOpacity(FLinearColor::Black)]
				+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(1080)[SNew(SImage).Image(&HoleBrush)]]
				+ SHorizontalBox::Slot().FillWidth(1)[SNew(SImage).Image(W).ColorAndOpacity(FLinearColor::Black)]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 40)
			[
				SNew(SBox).Visibility(Show([](const ABRPlayerSystems& P) { return P.GetMode() == EBRMode::Peephole; }))[BRUi::Label(LOCTEXT("PeepBack", "[E] Step back"), 14)]
			]
			// --- camcorder
			+ SOverlay::Slot()
			[
				SNew(SOverlay).Visibility(Show([](const ABRPlayerSystems& P) { return P.IsViewfinder(); }))
				+ SOverlay::Slot()[SNew(SBRViewfinder).Systems(S)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 34)[BRUi::Label(LOCTEXT("CamKeys", "[LMB] Record     [Wheel] Zoom     [N] Night view     [RMB] Lower camera"), 11, FSlateColor(FLinearColor(0.9f, 0.9f, 0.9f, 0.6f)))]
			]
			// --- reticle and prompt
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride_Lambda([this] { return S.IsValid() && S->GetFocus() ? 7.f : 4.f; }).HeightOverride_Lambda([this] { return S.IsValid() && S->GetFocus() ? 7.f : 4.f; })
				.Visibility(Show([](const ABRPlayerSystems& P) { return P.GetMode() == EBRMode::Normal && !P.IsViewfinder(); }))
				[SNew(SImage).Image(W).ColorAndOpacity_Lambda([this] { return FLinearColor(1, 1, 1, S.IsValid() && S->GetFocus() ? 0.9f : 0.3f); })]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 90, 0, 0)
			[
				SNew(SBox).Visibility(Show([](const ABRPlayerSystems& P) { return P.GetFocus() != nullptr && !P.Dialogue->IsChoosing(); }))
				[BRUi::Plate(BRUi::Label(TAttribute<FText>::CreateLambda([this] { return S.IsValid() ? FText::FromString(S->GetPrompt()) : FText::GetEmpty(); }), 15))]
			]
			+ SOverlay::Slot()[SNew(SImage).Image(W).ColorAndOpacity(Tint([](const ABRPlayerSystems& P) { return P.Camcorder ? P.Camcorder->GetBlink() : 0.f; }, FLinearColor::Black))]
			// --- chore in progress
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 40)
			[
				SNew(SBox).Visibility(Show([](const ABRPlayerSystems& P) { return P.IsChoreRunning(); }))[BRUi::Label(LOCTEXT("StopChore", "[Q] Stop"), 13, FSlateColor(FLinearColor(0.9f, 0.9f, 0.88f, 0.65f)))]
			]
			// --- time capsule in the hands
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 70)
			[
				SNew(SVerticalBox).Visibility(Show([](const ABRPlayerSystems& P) { return P.GetMode() == EBRMode::Capsule; }))
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[BRUi::Label(TAttribute<FText>::CreateLambda([this] { return S.IsValid() ? S->Capsule->GetTitle() : FText::GetEmpty(); }), 24, FSlateColor(FLinearColor::White), TEXT("Bold"))]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 16)
				[SNew(STextBlock).Font(BRUi::Font(15)).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f)).ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.78f)).Text_Lambda([this] { return S.IsValid() ? S->Capsule->GetNote() : FText::GetEmpty(); })]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[BRUi::Label(TAttribute<FText>::CreateLambda([this] { return S.IsValid() ? S->Capsule->GetKeys() : FText::GetEmpty(); }), 14)]
			]
			// --- inspection, subtitles, objectives, hints
			+ SOverlay::Slot()[MakeInspect()]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 125)[MakeDialogue()]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(48, 48)
			[
				SNew(SBorder).BorderImage(W).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.35f)).Padding(FMargin(18, 14))
				.Visibility(Show([](const ABRPlayerSystems& P) { return P.GetObjectivesAlpha() > 0.f && !P.IsViewfinder() && P.GetMode() != EBRMode::Debug; }))
				.ColorAndOpacity_Lambda([this] { return FLinearColor(1, 1, 1, S.IsValid() ? S->GetObjectivesAlpha() : 0.f); })
				[MakeObjectives()]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 230, 0, 0)
			[
				SNew(SBorder).BorderImage(W).Padding(FMargin(14, 6)).BorderBackgroundColor(Tint([](const ABRPlayerSystems& P) { return P.GetHintAlpha() * 0.38f; }, FLinearColor::Black))
				[
				SNew(STextBlock).Font(BRUi::Font(17)).ShadowOffset(FVector2D(1, 1)).ShadowColorAndOpacity_Lambda([this] { return FLinearColor(0, 0, 0, S.IsValid() ? 0.8f * S->GetHintAlpha() : 0.f); })
				.ColorAndOpacity(Tint([](const ABRPlayerSystems& P) { return P.GetHintAlpha(); }, FLinearColor(0.95f, 0.93f, 0.85f)))
				.Text_Lambda([this] { return S.IsValid() ? S->GetHint() : FText::GetEmpty(); })
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(56, 60)
			[
				SNew(SBorder).BorderImage(W).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.5f)).Padding(FMargin(16, 9))
				.Visibility(Show([](const ABRPlayerSystems& P) { return P.GetPhoneNotice() > 0.f; }))
				.ColorAndOpacity_Lambda([this] { return FLinearColor(1, 1, 1, S.IsValid() ? S->GetPhoneNotice() : 0.f); })
				.RenderTransform_Lambda([this] { return S.IsValid() && S->IsBuzzing() ? TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2D(FMath::Sin(FPlatformTime::Seconds() * 95.0) * 3.0, 0))) : TOptional<FSlateRenderTransform>(); })
				[BRUi::Label(LOCTEXT("NewMessage", "New message     [P] Phone"), 15)]
			]
			// --- eyelids
			+ SOverlay::Slot().VAlign(VAlign_Top)
			[
				SNew(SBox).Clipping(EWidgetClipping::ClipToBounds).Visibility(Show([](const ABRPlayerSystems& P) { return P.GetEyelids() > 0.f; }))
				.HeightOverride_Lambda([this] { return S.IsValid() ? 720.f * S->GetEyelids() : 0.f; })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().FillHeight(1)[SNew(SImage).Image(W).ColorAndOpacity(FLinearColor::Black)]
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(170)[SNew(SComplexGradient).HasAlphaBackground(false).Orientation(Orient_Horizontal).GradientColors(TArray<FLinearColor>{ FLinearColor::Black, FLinearColor(0, 0, 0, 0.55f), FLinearColor(0, 0, 0, 0) })]]
				]
			]
			+ SOverlay::Slot().VAlign(VAlign_Bottom)
			[
				SNew(SBox).Clipping(EWidgetClipping::ClipToBounds).Visibility(Show([](const ABRPlayerSystems& P) { return P.GetEyelids() > 0.f; }))
				.HeightOverride_Lambda([this] { return S.IsValid() ? 720.f * S->GetEyelids() : 0.f; })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(170)[SNew(SComplexGradient).HasAlphaBackground(false).Orientation(Orient_Horizontal).GradientColors(TArray<FLinearColor>{ FLinearColor(0, 0, 0, 0), FLinearColor(0, 0, 0, 0.55f), FLinearColor::Black })]]
					+ SVerticalBox::Slot().FillHeight(1)[SNew(SImage).Image(W).ColorAndOpacity(FLinearColor::Black)]
				]
			]
			// --- fade and title card, above everything
			+ SOverlay::Slot()[SNew(SImage).Image(W).ColorAndOpacity(Tint([](const ABRPlayerSystems& P) { return P.GetFade(); }, FLinearColor::Black))]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[SNew(STextBlock).Font(BRUi::Font(20)).ColorAndOpacity(Tint([](const ABRPlayerSystems& P) { return P.GetTitleAlpha(); }, FLinearColor(0.7f, 0.68f, 0.6f))).Text_Lambda([this] { return S.IsValid() ? S->TitleDate : FText::GetEmpty(); })]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 14)
				[SNew(STextBlock).Font(BRUi::Font(44, TEXT("Light"))).ColorAndOpacity(Tint([](const ABRPlayerSystems& P) { return P.GetTitleAlpha(); }, FLinearColor::White)).Text_Lambda([this] { return S.IsValid() ? S->TitleText : FText::GetEmpty(); })]
			]
		]
	];
}

#undef LOCTEXT_NAMESPACE
