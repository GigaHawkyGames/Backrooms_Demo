// Direction of the legs, filtered: the 8-direction blend space gets a clean direction instead of the raw one of the velocity.
#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BRLocomotion.generated.h"

/** Shape of the crouched body. Lengths in cm for a leg of 87 cm (170 cm tall), scaled to the character. */
USTRUCT(BlueprintType)
struct FBRCrouchPose
{
	GENERATED_BODY()
	/** How much the hips go down and back */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Drop = 36.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Back = 17.f;
	/** Walking crouched the hips stay this much higher than standing still */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Rise = 7.f;
	/** Forward lean of the hips and of the whole back above them; the neck undoes most of it so that the eyes look ahead */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float HipLean = 13.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float BackLean = 17.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float NeckLift = 22.f;
	/** Knees to the outside: 0 = straight ahead */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Knees = 0.17f;
	/** Largest bend of the ankle; beyond it the heel leaves the floor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Ankle = 27.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Elbows = 48.f;
	/** Length of the steps, compared with walking upright */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float Stride = 0.7f;
	/** Standing still: one foot ahead, the other behind */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float FrontFoot = 13.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") float BackFoot = 13.f;
};

/** Evaluates the graph as always and then, while crouched, bends the finished pose. The feet stay where the graph put them, so slopes and all the directions keep working. */
USTRUCT()
struct FBRLocomotionProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FBRLocomotionProxy() {}
	explicit FBRLocomotionProxy(UAnimInstance* I) : FAnimInstanceProxy(I) {}
	virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode) override;
	void Bend(FPoseContext& Output);

	FBRCrouchPose Shape;
	/** 0 standing .. 1 crouched: hips, back (arrives a little later), steps, stance of the feet (each foot at its own moment) */
	float Hips = 0.f, Spine = 0.f, Steps = 0.f, Stance = 0.f;
	/** Time of this frame, and height of the hips without the bounce of the steps */
	float Delta = 0.f, Mean = 0.f;
	/** Direction of the movement, in the space of the mesh, and slope of the floor */
	FVector Move = FVector::ZeroVector, Floor = FVector::UpVector;
};

/**
 * Parent of ABP_Locomotion_8Dir_v004. The event graph of the blueprint writes the raw values "Direction" and "Speed"; this runs after it and before the anim graph.
 * - turning while walking: the velocity always lags behind the view, so part of that lag is removed with the direction of the keys
 * - the pelvis of the side steps (90) and of the back diagonals (135) is turned to opposite sides: the poses in between are never held, only crossed quickly
 * - reversals (W -> S, A -> D) change side while the feet are slow, without sweeping through every direction
 */
UCLASS()
class BACKROOMS_API UBRLocomotionAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float Smooth = 13.f;
	/** Fastest change, degrees per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float MaxRate = 520.f;
	/** How much the keys correct the lag of the velocity */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float FollowKeys = 0.6f;
	/** The poses between these two angles are mixtures of opposite hips */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float SideLimit = 94.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float BackLimit = 129.f;
	/** Speed of the change of hips, degrees per second, and how long the new side must be asked for before it starts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float CrossRate = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Locomotion") float CrossDelay = 0.09f;
	/** Crouching: follows the state of the character (ACharacter::Crouch) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Crouch") FBRCrouchPose Crouch;
	/** 0 standing .. 1 crouched, as seen in the pose */
	UFUNCTION(BlueprintPure, Category="Crouch") float GetCrouch() const { return Hips.X; }
	/** Unfiltered direction, for the tests */
	UFUNCTION(BlueprintPure, Category="Locomotion") float GetRawDirection() const { return Raw; }

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBRLocomotionProxy(this); }
private:
	double* Number(const TCHAR* Name) const;
	FVector2D Velocity = FVector2D::ZeroVector, Keys = FVector2D::ZeroVector;
	float Yaw = 0.f, Raw = 0.f, Now = 0.f, Hold = 0.f, Asked = 0.f;
	bool bMoving = false, bBack = false;
	/** Value and speed of the springs of the crouch */
	FVector2f Hips = FVector2f::ZeroVector, Spine = FVector2f::ZeroVector;
	float Steps = 0.f, Stance = 0.f;
};
