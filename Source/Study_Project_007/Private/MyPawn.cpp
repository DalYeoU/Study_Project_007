// Fill out your copyright notice in the Description page of Project Settings.


#include "MyPawn.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "MyGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"

// Sets default values
AMyPawn::AMyPawn()
	:InputMappingContext(nullptr),
	 MoveAction(nullptr),
	 LookAction(nullptr)
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	/// 캡슐을 컴포넌트로 지정
	CapsuleComp = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	RootComponent = CapsuleComp;
	
	/// 메시를 만들고 캡슐에 부착
	MeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	MeshComp->SetupAttachment(CapsuleComp);
	
	/// 스프링 암을 만들고 캡슐에 부착
	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArmComp->SetupAttachment(CapsuleComp);
	
	/// 카메라 생성 및 부착
	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(SpringArmComp);
	
	CapsuleComp->SetSimulatePhysics(false);
	MeshComp->SetSimulatePhysics(false);
	
	MeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
	
	SpringArmComp->TargetArmLength = 400.0f;
	SpringArmComp->SetRelativeRotation(FRotator(-15.0f, 0.0f, 0.0f));
	
	RotationSpeed = 90.f;
	MoveSpeed = 500.f;
	
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	if (SpringArmComp)
	{
		SpringArmComp->bInheritPitch = false;
		SpringArmComp->bInheritYaw = false;
		SpringArmComp->bInheritRoll = false;

		SpringArmComp->SetUsingAbsoluteRotation(true);
	}
	
}

// Called when the game starts or when spawned
void AMyPawn::BeginPlay()
{
	Super::BeginPlay();
	
	if (SpringArmComp)
	{
		SpringArmComp->SetUsingAbsoluteRotation(true);
        
		FRotator CurrentRot = SpringArmComp->GetComponentRotation();
		CurrentYaw = CurrentRot.Yaw;
		CurrentPitch = CurrentRot.Pitch;
	}
	
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InputMappingContext, 0);
		}
	}
}

// Called every frame
void AMyPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UE_LOG(LogTemp, Warning, TEXT("Speed: %f"), CurrentMovementSpeed);
	if (bIsJumping)
	{
		VerticalVelocity += Gravity * DeltaTime;
		AddActorWorldOffset(FVector(0.f, 0.f, VerticalVelocity * DeltaTime), true);

		if (GetActorLocation().Z <= 90.0f) 
		{
			SetActorLocation(FVector(GetActorLocation().X, GetActorLocation().Y, 90.0f));
			bIsJumping = false;
			VerticalVelocity = 0.0f;
		}
	}
}

// Called to bind functionality to input
void AMyPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyPawn::Move);
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Completed, this, &AMyPawn::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyPawn::Look);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMyPawn::DoJump);
	}
}

void AMyPawn::DoJump(const FInputActionValue& Value)
{
	if (!bIsJumping)
	{
		VerticalVelocity = 500.0f;
		bIsJumping = true;
		UE_LOG(LogTemp, Warning, TEXT("Jump Start!"));
	}
}

void AMyPawn::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
    
	if (!MovementVector.IsNearlyZero())
	{
		CurrentMovementSpeed = MoveSpeed;
		const FRotator YawRotation(0.f, CurrentYaw, 0.f);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		const FVector MoveDirection = (ForwardDirection * MovementVector.Y) + (RightDirection * MovementVector.X);

		if (!MoveDirection.IsNearlyZero())
		{
			SetActorRotation(MoveDirection.Rotation());
			AddActorWorldOffset(MoveDirection * MoveSpeed * GetWorld()->GetDeltaSeconds(), true);
		}
	}
	else
	{
		CurrentMovementSpeed = 0.0f;
	}
}

void AMyPawn::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	CurrentYaw += LookAxisVector.X * RotationSpeed * GetWorld()->GetDeltaSeconds();
	CurrentPitch = FMath::Clamp(CurrentPitch + (LookAxisVector.Y * RotationSpeed * GetWorld()->GetDeltaSeconds()), -60.f, 60.f);

	if (SpringArmComp)
	{
		FRotator FinalRot = FRotator(CurrentPitch, CurrentYaw, 0.f);
		SpringArmComp->SetWorldRotation(FinalRot);
       
		if (CameraComp)
		{
			CameraComp->SetWorldRotation(FinalRot);
		}
	}
}