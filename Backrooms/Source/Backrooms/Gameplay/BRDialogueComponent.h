// Plays dialogues and monologues: subtitles, optional audio, choices, conditions, events. Never blocks movement.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BRData.h"
#include "BRDialogueComponent.generated.h"

class UAudioComponent;

UCLASS()
class BACKROOMS_API UBRDialogueComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UBRDialogueComponent();

	/** SpeakerActor is optional: the audio comes from it (3D) */
	UFUNCTION(BlueprintCallable, Category="Backrooms|Dialogue") void Play(UBRDialogue* Dialogue, AActor* SpeakerActor = nullptr);
	UFUNCTION(BlueprintCallable, Category="Backrooms|Dialogue") void StopAll();
	UFUNCTION(BlueprintPure, Category="Backrooms|Dialogue") bool IsPlaying(const UBRDialogue* Dialogue = nullptr) const;

	UFUNCTION(BlueprintPure, Category="Backrooms|Dialogue") bool IsChoosing() const { return bChoosing && !bFar; }
	const TArray<FBRDialogueChoice>& GetChoices() const { return ActiveChoices; }
	int32 GetSelected() const { return Selected; }
	void MoveSelection(int32 Delta);
	void Confirm();

	bool HasSubtitle() const { return Current != nullptr && Line >= 0 && !bFar; }
	FText GetSpeaker() const;
	FText GetText() const;
	/** The person talking is too far away: no subtitle, no voice, no choices */
	UFUNCTION(BlueprintPure, Category="Backrooms|Dialogue") bool IsOutOfRange() const { return bFar; }
	/** 1 near, 0 out of range */
	UFUNCTION(BlueprintPure, Category="Backrooms|Dialogue") float GetLoudness() const { return Loudness; }
	UFUNCTION(BlueprintPure, Category="Backrooms|Dialogue") int32 GetLine() const { return Current ? Line : -1; }

	virtual void TickComponent(float DeltaTime, ELevelTick Type, FActorComponentTickFunction* Fn) override;

private:
	struct FQueued { TWeakObjectPtr<UBRDialogue> Dialogue; TWeakObjectPtr<AActor> Speaker; };
	void Begin(UBRDialogue* Dialogue, AActor* SpeakerActor);
	void GoTo(int32 Index);
	void Advance(FName Next);
	void Finish();
	void UpdateDistance();

	UPROPERTY() TObjectPtr<UBRDialogue> Current;
	UPROPERTY() TObjectPtr<UAudioComponent> Voice;
	UPROPERTY() TArray<FBRDialogueChoice> ActiveChoices;
	TArray<FQueued> Queue;
	TWeakObjectPtr<AActor> Speaker;
	int32 Line = -1;
	int32 Selected = 0;
	float Remaining = 0.f;
	bool bChoosing = false, bFar = false;
	float Loudness = 1.f, LineTime = 0.f;
};
