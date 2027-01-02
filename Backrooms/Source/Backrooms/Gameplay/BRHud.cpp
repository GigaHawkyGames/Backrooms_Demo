#include "BRHud.h"
#include "BRCamcorder.h"
#include "BRCapsuleView.h"
#include "BRFootage.h"
#include "BRDialogueComponent.h"
#include "BRInteraction.h"
#include "BRMicrophone.h"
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
	// one drawing for both screens: sizes for a picture of 1080 lines. On the small one the letters are bigger, and shrink on the way to the eye
	const float U = Z.Y / 1080.f, Way = FMath::SmoothStep(0.2f, 0.8f, Cam->GetEye());
	// what is in the corners and at the bottom is larger than the zoom scale on the right
	const float Fine = U * (bSmall ? FMath::Lerp(1.8f, 1.f, Way) : 1.f), Large = U * (bSmall ? FMath::Lerp(1.9f, 1.65f, Way) : 1.65f);
	float K = Large;
	const float Mx = Z.X * 0.052f, My = Z.Y * 0.075f;
	const FLinearColor Ink(0.80f, 0.82f, 0.77f, 0.88f), Dim(0.80f, 0.82f, 0.77f, 0.42f), Red(0.62f, 0.055f, 0.04f, 0.95f);
	const FSlateBrush* Box = BRUi::White();
	const auto Lines = [&](TArray<FVector2D> P, const FLinearColor& C, float W = 2.f)
	{
		TArray<FVector2D> D = P;
		FSlateDrawElement::MakeLines(Out, Layer + 1, G.ToPaintGeometry(), MoveTemp(D), ESlateDrawEffect::None, FLinearColor(0.01f, 0.01f, 0.01f, 0.5f * C.A), true, (W + 1.6f) * K);
		FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), MoveTemp(P), ESlateDrawEffect::None, C, true, W * K);
	};
	const auto Rect = [&](FVector2D P, FVector2D Size, const FLinearColor& C) { FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(Size + FVector2D(2, 2) * K, FSlateLayoutTransform(P - FVector2D(1, 1) * K)), Box, ESlateDrawEffect::None, FLinearColor(0.01f, 0.01f, 0.01f, 0.45f * C.A)); FSlateDrawElement::MakeBox(Out, Layer + 2, G.ToPaintGeometry(Size, FSlateLayoutTransform(P)), Box, ESlateDrawEffect::None, C); };
	const auto Arc = [](FVector2D C, float R, float From, float To, int32 N) { TArray<FVector2D> P; for (int32 i = 0; i <= N; ++i) { const float A = FMath::DegreesToRadians(FMath::Lerp(From, To, float(i) / N)); P.Add(C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R); } return P; };
	const auto Text = [&](const FString& T, FVector2D P, float Size, const FLinearColor& C, float Align = 0.f, const TCHAR* Face = TEXT("Regular"))
	{
		FSlateFontInfo F = BRUi::Font(FMath::Max(FMath::RoundToInt(Size * K), 5), Face);
		F.OutlineSettings.OutlineSize = 1; F.OutlineSettings.OutlineColor = FLinearColor(0.01f, 0.01f, 0.01f, 0.62f * C.A); // reads on white walls too
		const FVector2D W = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, F);
		const FVector2D At = P - FVector2D(W.X * Align, 0);
		FSlateDrawElement::MakeText(Out, Layer + 1, G.ToPaintGeometry(W, FSlateLayoutTransform(At + FVector2D(1.4f, 1.4f) * K)), T, F, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.6f * C.A));
		FSlateDrawElement::MakeText(Out, Layer + 2, G.ToPaintGeometry(W, FSlateLayoutTransform(At)), T, F, ESlateDrawEffect::None, C);
		return W.X;
	};
	const bool bRec = Cam->IsRecording(), bNight = Cam->IsNight(), bMic = Cam->IsMicrophoneOn();

	// --- top left: counter of the tape first, state below it
	{
		const int32 Sec = int32(Cam->GetRecordTime());
		Text(FString::Printf(TEXT("%d:%02d:%02d"), Sec / 3600, Sec / 60 % 60, Sec % 60), FVector2D(Mx, My), 19, Ink);
		const FVector2D P(Mx, My + 33 * K);
		if (bRec)
		{
			if (FMath::Fmod(Cam->GetRecordTime(), 1.4f) < 0.9f) Rect(P + FVector2D(1, 5) * K, FVector2D(11, 11) * K, Red);
			Text(TEXT("REC"), P + FVector2D(19 * K, 0), 13, Ink, 0.f, TEXT("Bold"));
		}
		else Text(TEXT("STANDBY"), P, 13, FLinearColor(Ink.R, Ink.G, Ink.B, 0.6f));
	}
	// --- top right: battery (always the same: it does not run out yet), remaining tape, format
	{
		const FVector2D Size(34 * K, 15 * K), B(Z.X - Mx - Size.X - 4 * K, My + 5 * K);
		Lines({ B, B + FVector2D(Size.X, 0), B + Size, B + FVector2D(0, Size.Y), B }, Ink, 1.6f);
		Rect(B + FVector2D(Size.X + 1 * K, Size.Y * 0.28f), FVector2D(3 * K, Size.Y * 0.44f), Ink);
		for (int32 i = 0; i < 4; ++i) Rect(B + FVector2D((3.5f + i * 7.f) * K, 3.5f * K), FVector2D(5 * K, Size.Y - 7 * K), Ink);
		Text(TEXT("82 min"), B + FVector2D(-12 * K, -2 * K), 12.5f, Ink, 1.f);
		Text(TEXT("HD  25p   16:9"), FVector2D(Z.X - Mx, My + 34 * K), 11, FLinearColor(Ink.R, Ink.G, Ink.B, 0.55f), 1.f);
	}
	// --- what is switched on, one below the other on the left edge
	{
		float Y = My + 78 * K;
		const auto Row = [&](const TCHAR* Name) { Text(Name, FVector2D(Mx + 27 * K, Y - 1 * K), 11.5f, Ink); Y += 30 * K; };
		if (bNight)
		{
			const FVector2D C(Mx + 9 * K, Y + 8 * K); // moon
			TArray<FVector2D> P = Arc(C, 8.5f * K, 50.f, 310.f, 18); P.Append(Arc(C + FVector2D(6.6f * K, 0), 6.55f * K, 263.f, 97.f, 12)); { const FVector2D First = P[0]; P.Add(First); }
			Lines(MoveTemp(P), Ink, 1.5f);
			Row(TEXT("0 LUX"));
		}
		if (bMic)
		{
			const FVector2D C(Mx + 7 * K, Y + 8 * K); // long microphone pointing ahead, and what it picks up
			Lines({ C + FVector2D(-6, -3) * K, C + FVector2D(5, -3) * K, C + FVector2D(5, 3) * K, C + FVector2D(-6, 3) * K, C + FVector2D(-6, -3) * K }, Ink, 1.5f);
			Lines(Arc(C + FVector2D(4 * K, 0), 6.f * K, -42.f, 42.f, 6), Ink, 1.4f); Lines(Arc(C + FVector2D(4 * K, 0), 10.f * K, -42.f, 42.f, 8), Ink, 1.4f);
			Row(TEXT("ZOOM MIC"));
		}
	}
	// --- bottom left: sound meters, a row of small marks for each side. Without the microphone they are only an outline
	if (const UBRMicrophoneComponent* Mic = S->Microphone)
	{
		const int32 N = 18; const float Bar = 6.5f * K, Gap = 2.5f * K;
		for (int32 c = 0; c < 2; ++c)
		{
			const FVector2D P(Mx, Z.Y - My - (c ? 13.f : 30.f) * K);
			Text(c ? TEXT("R") : TEXT("L"), P - FVector2D(0, 4 * K), 10.5f, bMic ? Ink : Dim);
			const float V = Mic->GetLevel(c) * N;
			for (int32 i = 0; i < N; ++i)
			{
				const bool bOn = i < V, bLoud = i >= N - 3;
				FLinearColor C = bOn ? (bLoud ? FLinearColor(0.70f, 0.36f, 0.12f, 0.9f) : Ink) : FLinearColor(Dim.R, Dim.G, Dim.B, bMic ? 0.24f : 0.12f);
				Rect(P + FVector2D(20 * K + i * (Bar + Gap), 0), FVector2D(Bar, 8 * K), C);
			}
		}
	}
	// --- bottom middle: what the automatic exposure does
	{
		const float Zo = FMath::Loge(Cam->GetZoom()) / FMath::Loge(FMath::Max(Cam->MaxZoom, 1.01f));
		Text(bNight ? FString::Printf(TEXT("AUTO    F%.1f    1/25    +18dB"), 1.8f + Zo) : FString::Printf(TEXT("AUTO    F%.1f    1/50"), 1.8f + Zo), FVector2D(Z.X * 0.5f, Z.Y - My - 17 * K), 11.5f, FLinearColor(Ink.R, Ink.G, Ink.B, 0.58f), 0.5f);
		K = Fine;
		// --- right edge: zoom, T above and W below
		const float H = 168 * K, X = Z.X - Mx - 7 * K, Y0 = Z.Y * 0.5f - H * 0.5f, A = FMath::Max(Cam->GetZoomBar(), Cam->GetZoom() > 1.02f ? 0.6f : 0.f);
		const FLinearColor C = FMath::Lerp(Dim, Ink, A);
		Text(TEXT("T"), FVector2D(X, Y0 - 24 * K), 11.5f, C, 0.5f); Text(TEXT("W"), FVector2D(X, Y0 + H + 6 * K), 11.5f, C, 0.5f);
		Lines({ FVector2D(X, Y0), FVector2D(X, Y0 + H) }, C, 1.3f);
		for (int32 i = 0; i <= 4; ++i) Lines({ FVector2D(X - 3 * K, Y0 + H * i / 4.f), FVector2D(X + 3 * K, Y0 + H * i / 4.f) }, C, 1.2f);
		const float Y = Y0 + H * (1.f - Zo);
		Rect(FVector2D(X - 7 * K, Y - 2 * K), FVector2D(14 * K, 4 * K), C);
		if (A > 0.f) Text(FString::Printf(TEXT("%.1fx"), Cam->GetZoom()), FVector2D(X - 15 * K, Y - 9 * K), 11.5f, FLinearColor(Ink.R, Ink.G, Ink.B, Ink.A * A), 1.f);
	}
	K = Large;
	// --- date of the story
	if (const UBRNarrativeSubsystem* Story = UBRNarrativeSubsystem::Get(S.Get()))
	{
		const FDateTime D = Story->GetPhoneTime();
		Text(FString::Printf(TEXT("%02d.%02d.%d"), D.GetDay(), D.GetMonth(), D.GetYear()), FVector2D(Z.X - Mx, Z.Y - My - 38 * K), 12, Ink, 1.f);
		Text(FString::Printf(TEXT("%02d:%02d"), D.GetHour(), D.GetMinute()), FVector2D(Z.X - Mx, Z.Y - My - 17 * K), 12, Ink, 1.f);
	}
	K = Fine;
	// --- framing: four short corners near the edges and a dot
	{
		const FVector2D Half(Z.X * 0.36f, Z.Y * 0.345f), Mid = Z * 0.5f; const FLinearColor C(0.85f, 0.87f, 0.82f, 0.22f); const float L = 24 * U;
		for (int32 x = -1; x <= 1; x += 2) for (int32 y = -1; y <= 1; y += 2)
		{
			const FVector2D P = Mid + FVector2D(Half.X * x, Half.Y * y);
			Lines({ P - FVector2D(L * x, 0), P, P - FVector2D(0, L * y) }, C, 1.3f);
		}
		Rect(Mid - FVector2D(1.6f, 1.6f) * U, FVector2D(3.2f, 3.2f) * U, FLinearColor(0.85f, 0.87f, 0.82f, 0.38f));
	}
	// --- something worth recording: a ring of short marks that closes while it is in the picture
	if (const UBRFootageSubsystem* Film = UBRFootageSubsystem::Get(S.Get()))
	{
		const FVector2D Mid = Z * 0.5f;
		const float Part = Film->GetProgress(), Done = Film->GetSinceDone(), Begun = Film->GetSinceStart();
		const FLinearColor Hot(0.80f, 0.045f, 0.03f, 1.f);
		const float Fade = Part >= 0.f ? 1.f : 1.f - FMath::SmoothStep(0.25f, 0.75f, Done);
		if (Fade > 0.f && (Part >= 0.f || Done < 1.f))
		{
			const int32 N = 72, On = Part >= 0.f ? FMath::Max(1, FMath::CeilToInt(Part * N)) : N;
			const float R = (Part >= 0.f ? 47.f : 47.f + 5.f * FMath::SmoothStep(0.f, 0.3f, Done)) * K;
			FLinearColor C = Hot; C.A *= Fade;
			for (int32 i = 0; i < On; ++i)
			{
				const float A = 2.f * PI * i / N; const FVector2D D(FMath::Sin(A), -FMath::Cos(A));
				TArray<FVector2D> P{ Mid + D * (R - 5.f * K), Mid + D * (R + 5.f * K) };
				FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), MoveTemp(P), ESlateDrawEffect::None, C, true, 2.4f * K);
			}
		}
		// the light of the record button, for a moment
		if (Part >= 0.f && Begun < 0.7f)
			for (int32 i = 0; i < 7; ++i)
			{
				FLinearColor C = Hot; C.A = 0.5f * (1.f - Begun / 0.7f) * (1.f - i / 7.f);
				FSlateDrawElement::MakeLines(Out, Layer + 2, G.ToPaintGeometry(), Arc(Mid, (1.6f + i * 3.2f) * K, 0.f, 360.f, 24), ESlateDrawEffect::None, C, true, 3.6f * K);
			}
		// kept: a small camcorder, and how to see it
		if (const float A = FMath::SmoothStep(0.15f, 0.45f, Done) * (1.f - FMath::SmoothStep(4.6f, 5.4f, Done)); A > 0.f && Part < 0.f)
		{
			const FLinearColor C(0.92f, 0.93f, 0.90f, A), Dark(0.01f, 0.01f, 0.01f, 0.75f * A);
			const FVector2D O = Mid - FVector2D(17, 9) * K;
			const auto Block = [&](float X, float Y, float W, float H, const FLinearColor& Q, int32 Up) { FSlateDrawElement::MakeBox(Out, Layer + 2 + Up, G.ToPaintGeometry(FVector2D(W, H) * K, FSlateLayoutTransform(O + FVector2D(X, Y) * K)), Box, ESlateDrawEffect::None, Q); };
			Block(-2, -2, 27, 22, Dark, 0); Block(24, 2, 13, 14, Dark, 0); Block(0, 0, 23, 18, C, 1);
			for (int32 i = 0; i < 9; ++i) Block(25 + i, 8.5f - i * 0.62f, 1.1f, 1 + i * 1.24f, C, 1);
			Block(4, 4, 6, 6, FLinearColor(0.7f, 0.04f, 0.03f, A), 2);
			if (!bSmall)
			{
				Text(TEXT("SAVED"), Mid + FVector2D(0, 58 * K), 19, C, 0.5f, TEXT("Bold"));
				Text(TEXT("[R]  View recording"), Mid + FVector2D(0, 88 * K), 16, FLinearColor(Ink.R, Ink.G, Ink.B, 0.95f * A), 0.5f);
			}
		}
	}
	return Layer + 4;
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
			BRUi::Plate(BRUi::Label(TAttribute<FText>::CreateLambda([this, Item]
			{
				if (!Item()) return FText::GetEmpty();
				const FBRInspectAction* A = S->GetInspectAction();
				const bool bOwned = Item()->bCollectible && !S->HasInspectSource(); // already ours, only looking at it
				FString T = bOwned ? TEXT("[E] Put away") : Item()->bCollectible ? TEXT("[E] Take") : TEXT("[E] Put back");
				if (A) T += TEXT("     [F] ") + (S->IsReading() ? FString(TEXT("Stop reading")) : A->Verb.ToString());
				if (Item()->bCollectible && !bOwned) T += TEXT("     [Q] Put back");
				return FText::FromString(T + TEXT("     [Mouse] Rotate     [Wheel] Zoom"));
			}), 16))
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
		[BRUi::Plate(BRUi::Label(LOCTEXT("ChoiceKeys", "[Wheel / Arrows] Choose     [E] Answer"), 14))]
	];
}

/** Right half of the screen: question, options, then the confirmation of the one chosen */
TSharedRef<SWidget> SBRHud::MakeDecision()
{
	const auto V = [this]() -> const UBRCapsuleView* { return S.IsValid() && S->GetMode() == EBRMode::Capsule && S->Capsule->IsDeciding() ? S->Capsule.Get() : nullptr; };
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 i = 0; i < 5; ++i)
	{
		const auto On = [V, i] { return V() && V()->GetOption() == i; };
		List->AddSlot().AutoHeight().Padding(0, 5)
		[
			SNew(SBorder).BorderImage(BRUi::White()).Padding(FMargin(26, 14))
			.Visibility_Lambda([V, i] { return V() && i < V()->GetOptionCount() && (!V()->IsConfirming() || V()->GetOption() == i) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.BorderBackgroundColor_Lambda([On] { return On() ? FLinearColor(0.62f, 0.50f, 0.20f, 0.96f) : FLinearColor(0.02f, 0.02f, 0.02f, 0.72f); })
			[
				SNew(STextBlock).Text_Lambda([V, i] { return V() ? V()->GetOptionText(i) : FText::GetEmpty(); })
				.Font_Lambda([On] { return BRUi::Font(22, On() ? TEXT("Bold") : TEXT("Regular")); })
				.ColorAndOpacity_Lambda([On] { return On() ? FLinearColor(0.02f, 0.015f, 0.01f) : FLinearColor(0.85f, 0.85f, 0.82f); })
			]
		];
	}
	return SNew(SBox).WidthOverride(1120).Padding(FMargin(560, 0, 0, 0))
	.Visibility_Lambda([V] { return V() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
	[
		SNew(SBorder).BorderImage(BRUi::White()).BorderBackgroundColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f)).Padding(FMargin(28, 24))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 14)
			[
				SNew(STextBlock).Font(BRUi::Font(22, TEXT("Bold"))).AutoWrapText(true).ColorAndOpacity(FLinearColor(0.95f, 0.95f, 0.93f))
				.Text_Lambda([V] { return !V() ? FText::GetEmpty() : V()->IsConfirming() ? LOCTEXT("Sure", "Are you sure? This cannot be undone.") : V()->GetQuestion(); })
			]
			+ SVerticalBox::Slot().AutoHeight()[List]
		]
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
				// the keys, only the first times and only for a moment
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 128)
				[
					BRUi::Label(LOCTEXT("CamKeys", "[LMB] Record     [Wheel] Zoom     [F] Night vision     [V] Microphone     [Q] [E] Lean     [R] Recordings     [RMB] Lower"), 12, TAttribute<FSlateColor>::CreateLambda([this]
					{
						const UBRCamcorderComponent* C = S.IsValid() ? S->Camcorder.Get() : nullptr;
						const float T = C && C->GetTimesRaised() <= 3 ? C->GetSeenTime() : 100.f;
						return FSlateColor(FLinearColor(0.9f, 0.9f, 0.87f, 0.72f * FMath::SmoothStep(0.25f, 0.6f, T) * (1.f - FMath::SmoothStep(5.f, 6.f, T))));
					}))
				]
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
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[BRUi::Plate(BRUi::Label(TAttribute<FText>::CreateLambda([this] { return S.IsValid() ? S->Capsule->GetKeys() : FText::GetEmpty(); }), 16))]
			]
			// --- what to do with the time capsule
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 60)[MakeDecision()]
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
			// --- skip, above the eyelids
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(56, 60)
			[
				SNew(SBorder).BorderImage(W).BorderBackgroundColor(FLinearColor(0, 0, 0, 0.5f)).Padding(FMargin(16, 9))
				.Visibility(Show([](const ABRPlayerSystems& P) { return P.GetSkipAlpha() > 0.f; }))
				.ColorAndOpacity_Lambda([this] { return FLinearColor(1, 1, 1, S.IsValid() ? S->GetSkipAlpha() : 0.f); })
				[BRUi::Label(LOCTEXT("SkipScene", "[Space] Skip"), 15)]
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
