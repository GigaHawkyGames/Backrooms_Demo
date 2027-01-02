#include "BRFootageMenu.h"
#include "BRPlayerSystems.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "Backrooms"

int32 SBRFootageMenu::Count() const
{
	const UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get());
	return !F ? 0 : bOwn ? F->GetOwn().Num() : F->GetMoments().Num();
}

FBRClipPtr SBRFootageMenu::At(int32 i) const
{
	const UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get());
	if (!F || i < 0 || i >= Count()) return nullptr;
	return bOwn ? F->GetOwn()[i] : F->FindMoment(F->GetMoments()[i].Id);
}

void SBRFootageMenu::Open(const FBRClipPtr& Clip)
{
	UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get());
	Boot = 0.f; bClip = false; Cursor = 0;
	if (!F) return;
	F->Close();
	if (!Clip) { bOwn = false; return; }
	bOwn = Clip->Id.IsNone();
	Cursor = FMath::Max(0, bOwn ? F->GetOwn().IndexOfByKey(Clip) : F->GetMoments().IndexOfByPredicate([&Clip](const FBRFilmEntry& E) { return E.Id == Clip->Id; }));
	bClip = At(Cursor) == Clip;
	if (bClip) F->Open(Clip);
}

void SBRFootageMenu::Move(int32 X, int32 Y)
{
	UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get());
	const int32 N = Count();
	if (!F || N == 0) return;
	if (bClip)
	{
		// the next one that can be played
		const int32 D = X + Y;
		for (int32 i = Cursor + D; D != 0 && i >= 0 && i < N; i += FMath::Sign(D)) if (const FBRClipPtr C = At(i)) { const bool b = F->IsPlaying(); Cursor = i; F->Open(C); F->SetPlaying(b); break; }
		return;
	}
	Cursor = FMath::Clamp(Cursor + X + Y * 3, 0, N - 1);
}

void SBRFootageMenu::Select()
{
	UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get());
	if (!F) return;
	if (bClip) { F->SetPlaying(!F->IsPlaying()); return; }
	if (const FBRClipPtr C = At(Cursor)) { bClip = true; F->Open(C); F->SetPlaying(true); }
}

void SBRFootageMenu::SwitchList() { if (!bClip) { bOwn = !bOwn; Cursor = 0; } }

bool SBRFootageMenu::Back()
{
	if (!bClip) return false;
	bClip = false;
	if (UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get())) F->Close();
	return true;
}

FString SBRFootageMenu::GetPage() const
{
	const FBRClipPtr C = bClip ? At(Cursor) : nullptr;
	return C ? TEXT("Clip:") + C->Title.ToString() : FString::Printf(TEXT("%s:%d"), bOwn ? TEXT("Own") : TEXT("Moments"), Cursor);
}

int32 SBRFootageMenu::OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	UBRFootageSubsystem* F = UBRFootageSubsystem::Get(S.Get());
	if (!F) return Layer;
	const FVector2D Z = G.GetLocalSize();
	const float U = Z.Y / 900.f;
	int32 L = Layer;
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("GenericWhiteBox");
	const FLinearColor Ink(0.86f, 0.88f, 0.86f), Dim(0.36f, 0.38f, 0.40f), Plate(0.016f, 0.019f, 0.026f), Blue(0.055f, 0.12f, 0.40f), Bright(0.16f, 0.30f, 0.78f), Amber(0.85f, 0.42f, 0.04f), Red(0.66f, 0.04f, 0.03f);
	const auto Rect = [&](float X, float Y, float W, float H, const FLinearColor& C) { FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2D(W, H) * U, FSlateLayoutTransform(FVector2D(X, Y) * U)), White, ESlateDrawEffect::None, C); };
	const auto Edge = [&](float X, float Y, float W, float H, float T, const FLinearColor& C) { Rect(X, Y, W, T, C); Rect(X, Y + H - T, W, T, C); Rect(X, Y, T, H, C); Rect(X + W - T, Y, T, H, C); };
	const auto Font = [&](float Size, const TCHAR* Face) { return FCoreStyle::GetDefaultFontStyle(Face, FMath::Max(FMath::RoundToInt(Size * U), 5)); };
	const auto Wide = [&](const FString& T, float Size, const TCHAR* Face) { return float(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, Font(Size, Face)).X) / U; };
	const auto Text = [&](const FString& T, float X, float Y, float Size, const FLinearColor& C, float Align = 0.f, const TCHAR* Face = TEXT("Regular"), bool bShade = false)
	{
		const FSlateFontInfo I = Font(Size, Face);
		const FVector2D M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(T, I);
		const FVector2D P(X * U - M.X * Align, Y * U);
		if (bShade) FSlateDrawElement::MakeText(Out, L, G.ToPaintGeometry(M, FSlateLayoutTransform(P + FVector2D(2, 2) * U)), T, I, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.85f));
		FSlateDrawElement::MakeText(Out, L + 1, G.ToPaintGeometry(M, FSlateLayoutTransform(P)), T, I, ESlateDrawEffect::None, C);
	};
	const auto Image = [&](int32 Slot, UTexture2D* T, float X, float Y, float W, float H)
	{
		Pictures[Slot].SetResourceObject(T); Pictures[Slot].ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY()); Pictures[Slot].DrawAs = ESlateBrushDrawType::Image;
		FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2D(W, H) * U, FSlateLayoutTransform(FVector2D(X, Y) * U)), &Pictures[Slot], ESlateDrawEffect::None, FLinearColor::White);
	};
	/** Buttons at the bottom: what it does, and its key on a light plate */
	const auto Button = [&](float X, const FString& Name, const FString& Key, float Align = 0.f)
	{
		const float K = FMath::Max(Wide(Key, 17, TEXT("Bold")) + 18, 34.f), W = Wide(Name, 20, TEXT("Regular")) + K + 52;
		X -= W * Align;
		Rect(X, 828, W, 44, FLinearColor(0.008f, 0.012f, 0.03f)); ++L;
		Rect(X + 2, 830, W - 4, 20, FLinearColor(0.10f, 0.17f, 0.46f)); Rect(X + 2, 850, W - 4, 20, Blue); ++L;
		Text(Name, X + 16, 834, 20, FLinearColor::White);
		Rect(X + W - K - 8, 836, K, 28, FLinearColor(0.80f, 0.81f, 0.78f)); ++L;
		Text(Key, X + W - 8 - K * 0.5f, 835, 17, FLinearColor(0.01f, 0.01f, 0.012f), 0.5f, TEXT("Bold"));
		L += 2;
		return W;
	};
	const auto Clock = [](float T) { const int32 Sec = FMath::FloorToInt(T); return FString::Printf(TEXT("%d:%02d"), Sec / 60, Sec % 60); };
	const auto Stamp = [](const FDateTime& D) { return FString::Printf(TEXT("%02d.%02d.%d   %02d:%02d"), D.GetDay(), D.GetMonth(), D.GetYear(), D.GetHour(), D.GetMinute()); };

	Rect(0, 0, 1600, 900, FLinearColor(0.004f, 0.005f, 0.007f)); ++L;
	if (Boot < 0.45f) { if (Boot > 0.12f) Text(TEXT("PLAYBACK"), 800, 424, 30, Dim, 0.5f, TEXT("Bold")); return L + 2; }

	// ---------------------------------------------------------------- one recording
	if (const FBRClipPtr C = bClip ? At(Cursor) : nullptr)
	{
		if (UTexture2D* T = F->GetScreen()) Image(6, T, 0, 0, 1600, 900);
		++L;
		// a strip above and another below, so that the letters are read over any picture
		Rect(0, 0, 1600, 74, FLinearColor(0, 0, 0, 0.55f)); Rect(0, 770, 1600, 130, FLinearColor(0, 0, 0, 0.62f)); ++L;
		Rect(0, 74, 1600, 3, FLinearColor(0.7f, 0.72f, 0.7f, 0.8f)); Rect(0, 767, 1600, 3, FLinearColor(0.7f, 0.72f, 0.7f, 0.8f)); ++L;
		if (F->IsPlaying()) for (int32 i = 0; i < 12; ++i) Rect(46 + i * 1.8f, 25 + i, 1.9f, 24 - i * 2, Ink); // triangle
		else { Rect(46, 25, 8, 24, Ink); Rect(60, 25, 8, 24, Ink); }
		Text(Clock(F->GetPlayTime()) + TEXT("  /  ") + Clock(FMath::Max(1.f, C->Length + 0.5f)), 92, 19, 24, Ink, 0.f, TEXT("Regular"), true);
		Text(C->Title.ToString(), 800, 17, 27, Ink, 0.5f, TEXT("Bold"), true);
		Text(Stamp(C->Stamp), 1556, 21, 21, Ink, 1.f, TEXT("Regular"), true);
		if (C->Frames.IsEmpty()) Text(TEXT("NO PICTURE"), 800, 420, 30, Dim, 0.5f, TEXT("Bold"));
		L += 2;
		Rect(46, 792, 1508, 8, FLinearColor(0.25f, 0.26f, 0.28f, 0.8f)); ++L;
		Rect(46, 792, 1508 * FMath::Clamp(F->GetPlayTime() / FMath::Max(C->Length, 0.01f), 0.f, 1.f), 8, Bright); ++L;
		float X = 46; X += Button(X, TEXT("Back"), TEXT("Q")) + 12; X += Button(X, TEXT("Previous"), TEXT("A")) + 12; Button(X, TEXT("Next"), TEXT("D"));
		Button(1554, F->IsPlaying() ? TEXT("Pause") : TEXT("Play"), TEXT("E"), 1.f);
		return L;
	}

	// ---------------------------------------------------------------- lists
	{
		float X = 46;
		const auto Tab = [&](const FString& Name, const FString& Many, bool bOn)
		{
			const float W = Wide(Name, 24, TEXT("Bold")) + Wide(Many, 21, TEXT("Regular")) + 62;
			if (bOn) Rect(X, 22, W, 52, Blue); else Rect(X, 22, W, 52, FLinearColor(0.02f, 0.023f, 0.03f));
			++L;
			Text(Name, X + 20, 27, 24, bOn ? FLinearColor::White : Dim, 0.f, TEXT("Bold")); Text(Many, X + W - 20, 30, 21, bOn ? Ink : Dim, 1.f);
			X += W + 8;
		};
		Tab(TEXT("KEY MOMENTS"), FString::Printf(TEXT("%d / %d"), F->CountFilmed(), F->GetMoments().Num()), !bOwn);
		Tab(TEXT("MY RECORDINGS"), FString::FromInt(F->GetOwn().Num()), bOwn);
		// battery, as in the viewfinder
		Edge(1498, 36, 50, 24, 2.5f, Ink); Rect(1549, 43, 5, 10, Ink); for (int32 i = 0; i < 4; ++i) Rect(1503.5f + i * 10.5f, 41, 8, 14, Ink);
		L += 2;
		Rect(0, 74, 1600, 3, FLinearColor(0.5f, 0.52f, 0.5f)); Rect(0, 806, 1600, 3, FLinearColor(0.5f, 0.52f, 0.5f)); ++L;
	}
	const int32 N = Count(), First = Cursor / 6 * 6;
	constexpr float W = 456, H = 256.5f, X0 = 74, Y0 = 104, Dx = 498, Dy = 350;
	if (N == 0)
	{
		Text(TEXT("NO RECORDINGS YET"), 800, 380, 32, Ink, 0.5f, TEXT("Bold"));
		if (bOwn) Text(TEXT("Raise the camcorder and record with the left mouse button"), 800, 436, 21, Dim, 0.5f);
	}
	for (int32 i = First; i < FMath::Min(N, First + 6); ++i)
	{
		const float X = X0 + (i - First) % 3 * Dx, Y = Y0 + (i - First) / 3 * Dy;
		const FBRClipPtr C = At(i);
		Rect(X, Y, W, H, Plate); ++L;
		if (C)
		{
			if (UTexture2D* T = F->GetStill(C)) Image(i - First, T, X, Y, W, H);
			else if (C->Frames.IsEmpty()) Text(TEXT("NO PICTURE"), X + W * 0.5f, Y + H * 0.5f - 16, 20, Dim, 0.5f);
			++L;
			const FString T = Clock(FMath::Max(1.f, C->Length + 0.5f)); const float Tw = Wide(T, 18, TEXT("Regular")) + 16;
			Rect(X + W - Tw - 8, Y + H - 38, Tw, 30, FLinearColor(0, 0, 0, 0.7f));
			if (C->bNew) Rect(X + 8, Y + 8, 62, 28, Amber);
			++L;
			Text(T, X + W - 16, Y + H - 38, 18, Ink, 1.f);
			if (C->bNew) Text(TEXT("NEW"), X + 39, Y + 7, 17, FLinearColor(0.01f, 0.01f, 0.01f), 0.5f, TEXT("Bold"));
			Text(C->Title.ToString(), X + 2, Y + H + 8, 22, Ink, 0.f, TEXT("Bold"));
			Text(Stamp(C->Stamp), X + 2, Y + H + 40, 17, Dim);
		}
		else
		{
			Edge(X, Y, W, H, 2, FLinearColor(0.045f, 0.05f, 0.062f)); ++L;
			Text(TEXT("?"), X + W * 0.5f, Y + 40, 104, FLinearColor(0.20f, 0.215f, 0.24f), 0.5f, TEXT("Bold"));
			Text(TEXT("? ? ?"), X + 2, Y + H + 8, 22, Dim, 0.f, TEXT("Bold"));
			Text(TEXT("Not recorded"), X + 2, Y + H + 40, 17, Dim);
		}
		L += 2;
		if (i == Cursor) Edge(X - 7, Y - 7, W + 14, H + 14, 5, FLinearColor(0.42f, 0.56f, 0.95f));
		++L;
	}
	float X = 46; X += Button(X, TEXT("Back"), TEXT("Q")) + 12; Button(X, bOwn ? TEXT("Key moments") : TEXT("My recordings"), TEXT("F"));
	if (N > 6) Text(FString::Printf(TEXT("%d / %d"), First / 6 + 1, (N + 5) / 6), 1000, 834, 20, Dim, 0.5f);
	if (N > 1) { Text(TEXT("[W] [A] [S] [D]  Choose"), 1300, 836, 18, Dim, 1.f); ++L; }
	if (At(Cursor)) Button(1554, TEXT("Play"), TEXT("E"), 1.f);
	return L;
}

#undef LOCTEXT_NAMESPACE
