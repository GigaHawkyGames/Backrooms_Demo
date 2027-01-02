// What the hands do to the picture while it is seen through the camcorder: weight, breathing, steps, leaning, zoom.
// It changes only the final point of view of each frame: the cameras of the character are not touched, so nothing has to be undone.
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "BRCameraFeel.generated.h"

class UBRCamcorderComponent;

UCLASS()
class BACKROOMS_API UBRCameraFeel : public UCameraModifier
{
	GENERATED_BODY()
public:
	TWeakObjectPtr<UBRCamcorderComponent> Camcorder;
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
	virtual bool ProcessViewRotation(AActor* ViewTarget, float DeltaTime, FRotator& OutViewRotation, FRotator& OutDeltaRot) override;

private:
	/** Spring of the lag of the picture behind the hands: angle and speed (yaw, pitch) */
	FVector2D Lag = FVector2D::ZeroVector, LagSpeed = FVector2D::ZeroVector;
	FRotator Last = FRotator::ZeroRotator;
	float Phase = 0.f, Pace = 0.f, Clock = 0.f, Weight = 0.f;
};
