// Copyright Remne Technologies AB.

#include "Runner/Runner.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Race/RaceState.h"
#include "Runner/RunnerEffects.h"
#include "Runner/RunnerMovement.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CapsuleRadius = 42;
	constexpr float CapsuleHalfHeight = 72;
	constexpr float WheelRadius = 34;
	/** Unreal keeps a walking character this far above the floor. */
	constexpr float FloorGap = 2;
	/** Of the neck's end over the axle. */
	constexpr float NeckHeight = 80.5f;
	/** The head turns this far to the side, in degrees. */
	constexpr double HeadTurnMost = 65;

	constexpr float ArmNear = 480;
	constexpr float ArmFar = 720;
	constexpr float ArmHeight = 110;
	constexpr float ViewNarrow = 88;
	constexpr float ViewWide = 112;
	constexpr float WallRoll = 12;
	/** The dip after a landing is a damped spring. */
	constexpr float DipStiffness = 180;
	constexpr float DipDamping = 18;
	constexpr float DipPerSpeed = 0.35f;
	constexpr float DipMost = 700;

	constexpr float GlowIdle = 5;
	constexpr float GlowDash = 60;

	UStaticMeshComponent* AddPart(ACharacter* Owner, const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetStaticMesh(Mesh);
		return Part;
	}
}

ARunner::ARunner(const FObjectInitializer& Initializer)
	: Super(Initializer.SetDefaultSubobjectClass<URunnerMovement>(CharacterMovementComponentName))
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> WheelMesh(TEXT("/Game/Models/SM_RunnerWheel.SM_RunnerWheel"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> BodyMesh(TEXT("/Game/Models/SM_RunnerBody.SM_RunnerBody"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> HeadMesh(TEXT("/Game/Models/SM_RunnerHead.SM_RunnerHead"));

	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;
	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);

	// On the mesh component, which Unreal moves smoothly between network updates.
	Robot = CreateDefaultSubobject<USceneComponent>(TEXT("Robot"));
	Robot->SetupAttachment(GetMesh());
	Robot->SetRelativeLocation(FVector(0, 0, -CapsuleHalfHeight + WheelRadius - FloorGap));
	Wheel = AddPart(this, TEXT("Wheel"), Robot, WheelMesh.Object);
	Body = AddPart(this, TEXT("Body"), Robot, BodyMesh.Object);
	Head = AddPart(this, TEXT("Head"), Robot, HeadMesh.Object);
	Head->SetRelativeLocation(FVector(0, 0, NeckHeight));
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Robot);
	Glow->SetRelativeLocation(FVector(-40, 0, 10));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(GlowIdle);
	Glow->SetAttenuationRadius(600);
	Glow->SetCastShadows(false);
	Effects = CreateDefaultSubobject<URunnerEffects>(TEXT("Effects"));

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(RootComponent);
	CameraArm->TargetArmLength = ArmNear;
	CameraArm->SocketOffset = FVector(0, 0, ArmHeight);
	CameraArm->bUsePawnControlRotation = true;
	CameraArm->bEnableCameraLag = true;
	CameraArm->CameraLagSpeed = 14;
	CameraArm->CameraLagMaxDistance = 140;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm);
	Camera->SetFieldOfView(ViewNarrow);
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = 0.35f;
}

URunnerMovement* ARunner::GetRunnerMovement() const
{
	return CastChecked<URunnerMovement>(GetCharacterMovement());
}

void ARunner::CreateKeys()
{
	const auto NewAction = [this](EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this);
		Action->ValueType = Type;
		return Action;
	};
	MoveAction = NewAction(EInputActionValueType::Axis2D);
	LookAction = NewAction(EInputActionValueType::Axis2D);
	JumpAction = NewAction(EInputActionValueType::Boolean);
	DashAction = NewAction(EInputActionValueType::Boolean);

	Keys = NewObject<UInputMappingContext>(this);
	// A key counts along X, which is sideways. Swizzle makes it forward, Negate turns it around.
	const auto MapMove = [this](FKey Key, bool bForward, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = Keys->MapKey(MoveAction, Key);
		if (bNegative)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(Keys));
		}
		if (bForward)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Keys));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);
	Keys->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Keys));
	Keys->MapKey(LookAction, EKeys::Mouse2D);
	Keys->MapKey(LookAction, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Keys));
	Keys->MapKey(JumpAction, EKeys::SpaceBar);
	Keys->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	Keys->MapKey(DashAction, EKeys::LeftShift);
	Keys->MapKey(DashAction, EKeys::RightMouseButton);
	Keys->MapKey(DashAction, EKeys::Gamepad_FaceButton_Left);
}

void ARunner::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	CreateKeys();
	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (UEnhancedInputLocalPlayerSubsystem* Mappings = Player != nullptr ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()) : nullptr)
	{
		Mappings->ClearAllMappings();
		Mappings->AddMappingContext(Keys, 0);
	}
	UEnhancedInputComponent* Enhanced = CastChecked<UEnhancedInputComponent>(Input);
	Enhanced->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARunner::Move);
	Enhanced->BindAction(LookAction, ETriggerEvent::Triggered, this, &ARunner::Look);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Enhanced->BindAction(DashAction, ETriggerEvent::Started, this, &ARunner::Dash);
}

void ARunner::Move(const FInputActionValue& Value)
{
	const FVector2D Wanted = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0, GetControlRotation().Yaw, 0));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), Wanted.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Wanted.X);
}

void ARunner::Look(const FInputActionValue& Value)
{
	const FVector2D Wanted = Value.Get<FVector2D>();
	AddControllerYawInput(Wanted.X);
	AddControllerPitchInput(-Wanted.Y);
}

void ARunner::Dash()
{
	if (GetController() != nullptr && !GetController()->IsMoveInputIgnored())
	{
		GetRunnerMovement()->Dash();
	}
}

void ARunner::PlaceAt(const FTransform& Place)
{
	const FRotator Facing(0, Place.Rotator().Yaw, 0);
	GetRunnerMovement()->StopMovementImmediately();
	GetRunnerMovement()->ResetTimers();
	GetRunnerMovement()->SetMovementMode(MOVE_Falling);
	TeleportTo(Place.GetLocation() + FVector(0, 0, CapsuleHalfHeight + 10), Facing, false, true);
	ClientPlaced(Facing);
}

void ARunner::ClientPlaced_Implementation(FRotator Facing)
{
	GetRunnerMovement()->StopMovementImmediately();
	GetRunnerMovement()->ResetTimers();
	LastVelocity = FVector::ZeroVector;
	if (AController* Player = GetController())
	{
		Player->SetControlRotation(Facing);
	}
}

void ARunner::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	DipSpeed -= FMath::Clamp(static_cast<float>(-GetVelocity().Z) * DipPerSpeed, 0.f, DipMost);
}

void ARunner::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetNetMode() == NM_DedicatedServer || DeltaSeconds <= 0)
	{
		return;
	}
	ShowColor();
	PoseRobot(DeltaSeconds);
	if (IsLocallyControlled())
	{
		MoveCamera(DeltaSeconds);
	}
	Effects->Show(*this, Color, *Robot, *Camera);
}

void ARunner::ShowColor()
{
	const ARunnerState* State = GetPlayerState<ARunnerState>();
	if (State == nullptr || State->GetColor() == Color)
	{
		return;
	}
	Color = State->GetColor();
	Glow->SetLightColor(Color);
	for (UStaticMeshComponent* Part : { Wheel.Get(), Body.Get(), Head.Get() })
	{
		const int32 Slot = Part->GetMaterialIndex(TEXT("Glow"));
		if (UMaterialInstanceDynamic* Light = Part->CreateAndSetMaterialInstanceDynamic(Slot))
		{
			Light->SetVectorParameterValue(TEXT("Glow"), Color);
		}
	}
}

void ARunner::PoseRobot(float DeltaSeconds)
{
	const FVector Velocity = GetVelocity();
	const FVector Push = GetActorRotation().UnrotateVector((Velocity - LastVelocity) / DeltaSeconds);
	LastVelocity = Velocity;
	const double Forward = FVector::DotProduct(Velocity, GetActorForwardVector());

	// It balances: forward to speed up, back to brake, into curves and away from walls.
	const double WantedLean = -FMath::Clamp(Push.X / 160, -28.0, 28.0) - Forward / 140;
	const double WallTilt = -24 * GetRunnerMovement()->WallSide();
	const double WantedTilt = WallTilt != 0 ? WallTilt : FMath::Clamp(Push.Y / 220, -32.0, 32.0);
	Lean = FMath::FInterpTo(Lean, static_cast<float>(WantedLean), DeltaSeconds, 9);
	Tilt = FMath::FInterpTo(Tilt, static_cast<float>(WantedTilt), DeltaSeconds, 9);
	Robot->SetRelativeRotation(FRotator(Lean, 0, Tilt));

	WheelAngle = FMath::Fmod(WheelAngle + static_cast<float>(Forward) * DeltaSeconds / WheelRadius, UE_TWO_PI);
	Wheel->SetRelativeRotation(FQuat(FVector::YAxisVector, WheelAngle));

	// The head stays nearly level and looks where the player looks.
	const double Side = IsLocallyControlled() ? FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, GetControlRotation().Yaw) : 0;
	HeadTurn = FMath::FInterpTo(HeadTurn, static_cast<float>(FMath::Clamp(Side, -HeadTurnMost, HeadTurnMost)), DeltaSeconds, 7);
	Head->SetRelativeRotation(FRotator(-Lean * 0.7, HeadTurn, -Tilt * 0.6));
	Glow->SetIntensity(GetRunnerMovement()->IsDashing() ? GlowDash : GlowIdle);
}

void ARunner::MoveCamera(float DeltaSeconds)
{
	const URunnerMovement* Movement = GetRunnerMovement();
	const float Speed = FMath::Clamp(static_cast<float>(GetVelocity().Size2D()) / Movement->DashSpeed, 0.f, 1.f);
	DipSpeed += (-DipStiffness * Dip - DipDamping * DipSpeed) * DeltaSeconds;
	Dip += DipSpeed * DeltaSeconds;
	CameraArm->TargetArmLength = FMath::FInterpTo(CameraArm->TargetArmLength, FMath::Lerp(ArmNear, ArmFar, Speed), DeltaSeconds, 4);
	CameraArm->SocketOffset.Z = ArmHeight + Dip;
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, FMath::Lerp(ViewNarrow, ViewWide, Speed), DeltaSeconds, 6));
	const float Roll = FMath::FInterpTo(static_cast<float>(Camera->GetRelativeRotation().Roll), -WallRoll * Movement->WallSide(), DeltaSeconds, 6);
	Camera->SetRelativeRotation(FRotator(0, 0, Roll));
}
