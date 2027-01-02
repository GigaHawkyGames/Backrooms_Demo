#include "BRMicrophone.h"
#include "AudioDevice.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BillboardComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundSubmix.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#include "SubmixEffects/AudioMixerSubmixEffectEQ.h"

void UBRMicrophoneComponent::HandleEnvelope(const TArray<float>& E)
{
	Raw[0] = E.Num() > 0 ? E[0] : 0.f;
	Raw[1] = E.Num() > 1 ? E[1] : Raw[0];
}

void UBRMicrophoneComponent::Listen(bool bOn)
{
	FAudioDevice* Device = GetWorld() ? GetWorld()->GetAudioDeviceRaw() : nullptr;
	if (bOn == bMetering || !Device) return;
	bMetering = bOn;
	USoundSubmix& Main = Device->GetMainSubmixObject();
	FOnSubmixEnvelopeBP D; D.BindDynamic(this, &UBRMicrophoneComponent::HandleEnvelope);
	if (bOn) { Main.StartEnvelopeFollowing(this); Main.AddEnvelopeFollowerDelegate(this, D); }
	else { Main.RemoveEnvelopeFollowerDelegate(this, D); Main.StopEnvelopeFollowing(this); Raw[0] = Raw[1] = 0.f; }
}

void UBRMicrophoneComponent::Apply()
{
	const auto Mix = [this](float To) { return FMath::Lerp(1.f, To, Amount); };
	// the attenuations of the game have a neutral focus of 30 / 60 degrees: only these numbers change, and only while listening
	UGameplayStatics::SetGlobalListenerFocusParameters(this, Mix(FrontAngle / 30.f), Mix(RearAngle / 60.f), Mix(FrontDistance), Mix(RearDistance), Mix(FrontVolume), Mix(RearVolume), 1.f, 1.f);
	if (Amount > 0.f && !bEffects)
	{
		if (!Tone) { Tone = NewObject<USubmixEffectSubmixEQPreset>(this); Limiter = NewObject<USubmixEffectDynamicsProcessorPreset>(this); }
		UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(this, Tone);
		UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(this, Limiter);
		bEffects = true;
	}
	if (bEffects)
	{
		// a small capsule: no deep bass, a little more presence
		FSubmixEffectSubmixEQSettings E;
		const auto Band = [&E, this](float F, float W, float Db) { FSubmixEffectEQBand B; B.Frequency = F; B.Bandwidth = W; B.GainDb = Db * Amount; B.bEnabled = true; E.EQBands.Add(B); };
		Band(70.f, 2.f, -14.f); Band(2600.f, 1.6f, 4.f); Band(12500.f, 1.5f, -6.f);
		Tone->SetSettings(E);
		FSubmixEffectDynamicsProcessorSettings S;
		S.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Compressor;
		S.PeakMode = ESubmixEffectDynamicsPeakMode::Peak;
		S.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak; // both sides together: the direction of the sounds stays
		S.ThresholdDb = FMath::Lerp(0.f, Threshold, Amount); S.Ratio = Mix(Ratio); S.KneeBandwidthDb = 10.f;
		S.LookAheadMsec = 5.f; S.AttackTimeMsec = 4.f; S.ReleaseTimeMsec = 220.f; S.OutputGainDb = MakeUp * Amount;
		Limiter->SetSettings(S);
	}
	if (Amount <= 0.f && bEffects)
	{
		UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(this, Tone);
		UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(this, Limiter);
		bEffects = false;
	}
}

void UBRMicrophoneComponent::Advance(bool bListening, float Dt)
{
	const float Old = Amount;
	Amount = FMath::FInterpConstantTo(Amount, bListening ? 1.f : 0.f, Dt, 1.f / FMath::Max(FadeSeconds, 0.02f));
	if (Amount != Old) Apply();
	Listen(Amount > 0.f);
	for (int32 i = 0; i < 2; ++i)
	{
		const float Db = 20.f * FMath::LogX(10.f, FMath::Max(Raw[i], 1e-5f));
		const float To = Amount * FMath::Clamp((Db + 74.f) / 62.f, 0.f, 1.f);
		Level[i] = To > Level[i] ? FMath::FInterpTo(Level[i], To, Dt, 28.f) : FMath::FInterpConstantTo(Level[i], To, Dt, 1.5f);
	}
}

float UBRMicrophoneComponent::GetAim(FVector Location) const
{
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam || Amount <= 0.f) return 0.f;
	const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cam->GetCameraRotation().Vector() | (Location - Cam->GetCameraLocation()).GetSafeNormal(), -1.0, 1.0)));
	return Amount * (1.f - FMath::SmoothStep(FrontAngle, RearAngle, Angle));
}

void UBRMicrophoneComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Amount > 0.f) { Amount = 0.f; Apply(); }
	Listen(false);
	Super::EndPlay(Reason);
}

ABRSoundSpot::ABRSoundSpot()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.05f;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ABRSoundSpot::PlayOnce() { if (Sound) UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), Volume, 1.f, 0.f, Attenuation); }

void ABRSoundSpot::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bPlaying || (Next -= Dt) > 0.f) return;
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn || FVector::Dist(Pawn->GetActorLocation(), GetActorLocation()) > ActiveRadius) { Next = 0.5f; Left = 0; return; }
	if (Left <= 0) Left = FMath::Max(Repeats, 1);
	PlayOnce();
	Next = --Left > 0 ? Beat : FMath::FRandRange(Pause.X, Pause.Y);
}
