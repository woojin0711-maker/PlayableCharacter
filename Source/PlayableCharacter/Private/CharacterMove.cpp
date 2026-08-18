#include "CharacterMove.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"

#include "Components/InputComponent.h"




// Sets default values
ACharacterMove::ACharacterMove()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	SetRootComponent(Capsule);
	Capsule->InitCapsuleSize(42.0f, 96.0f);
	Capsule->SetSimulatePhysics(false);

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Capsule);
	Mesh->SetSimulatePhysics(false);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(Capsule);
	SpringArm->TargetArmLength = 300.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
}

void ACharacterMove::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (InputMappingContext)
			{
				Subsystem->AddMappingContext(InputMappingContext, 0);
			}
		}
	}
}
void ACharacterMove::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!MoveInput.IsNearlyZero())
	{
		FVector2D Input =
			MoveInput.GetClampedToMaxSize(1.0f);

		FVector MoveOffset(
			Input.Y,		// 앞/뒤
			Input.X,		// 좌/우
			0.0f
		);

		MoveOffset *= MoveSpeed * DeltaTime;

		AddActorLocalOffset(
			MoveOffset,
			true
		);
	}


	float Yaw = // 좌우
		LookInput.X *
		LookSpeed *
		DeltaTime;

	AddActorLocalRotation(
		FRotator(
			0.0f,
			Yaw,
			0.0f
		)
	);

	float Pitch = // 상하
		-LookInput.Y *
		LookSpeed *
		DeltaTime;

	FRotator ArmRotation =
		SpringArm->GetRelativeRotation();

	ArmRotation.Pitch =
		FMath::Clamp(
			ArmRotation.Pitch + Pitch,
			-70.0f,
			60.0f
		);

	SpringArm->SetRelativeRotation(ArmRotation);


	// 마우스 입력 초기화
	LookInput = FVector2D::ZeroVector;
}


void ACharacterMove::SetupPlayerInputComponent(
	UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent =
		Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(
				MoveAction,
				ETriggerEvent::Triggered,
				this,
				&ACharacterMove::Move
			);

			EnhancedInputComponent->BindAction(
				MoveAction,
				ETriggerEvent::Completed,
				this,
				&ACharacterMove::StopMove
			);

			EnhancedInputComponent->BindAction(
				MoveAction,
				ETriggerEvent::Canceled,
				this,
				&ACharacterMove::StopMove
			);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(
				LookAction,
				ETriggerEvent::Triggered,
				this,
				&ACharacterMove::Look
			);
		}
	}
}


// WASD 입력
void ACharacterMove::Move(
	const FInputActionValue& Value)
{
	MoveInput = Value.Get<FVector2D>();
}


// WASD에서 손 뗌
void ACharacterMove::StopMove(
	const FInputActionValue& Value)
{
	MoveInput = FVector2D::ZeroVector;
}


// 마우스 입력
void ACharacterMove::Look(
	const FInputActionValue& Value)
{
	LookInput = Value.Get < FVector2D>();
}