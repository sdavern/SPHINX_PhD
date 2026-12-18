// Fill out your copyright notice in the Description page of Project Settings.

#include "Avatar.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "PaperZDCharacter.h"
#include "Engine/LocalPlayer.h"

//DEFINE_LOG_CATEGORY(LogTemplateCharacter);

// Sets default values
AAvatar::AAvatar()
{
    GameItem = nullptr;

	GameItem = CreateDefaultSubobject<UGameItem>(TEXT("GameItem"));
    
	GameItem->Name = TEXT("Player");

	LastMovementDirection = FVector(0, 1, 0);

	IsHoldingItem = false;


    

}

// Called when the game starts or when spawned
void AAvatar::BeginPlay()
{
	Super::BeginPlay();


	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}

    SpringArm = FindComponentByClass<USpringArmComponent>();
    FVector ArmLoc = SpringArm->GetComponentLocation();
    ArmZ = ArmLoc.Z;
	
}

void AAvatar::Tick(float DeltaTime)
{
    if (SpringArm)
    {
        FVector CurrentLoc = SpringArm->GetComponentLocation();
        if (!FMath::IsNearlyEqual(CurrentLoc.Z, ArmZ))
        {
            SpringArm->SetWorldLocation(FVector(CurrentLoc.X, CurrentLoc.Y, ArmZ));
        }
    }
}



void AAvatar::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAvatar::Move);
	}
	else
	{
		//UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AAvatar::Move(const FInputActionValue& Value)
{

    if (!CanMove) return;
    FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {

        float InputMagnitude = MovementVector.Size();
        if (InputMagnitude > 0)
        {
 
            bool isDiagonalMovement = (FMath::Abs(MovementVector.X) > 0 && FMath::Abs(MovementVector.Y) > 0);
            float appliedSpeedModifier = isDiagonalMovement ? HalvedSpeedModifier : SpeedModifier;


            MovementVector *= appliedSpeedModifier;

            FVector ForwardMovement = GetActorForwardVector() * MovementVector.Y * GetWorld()->GetDeltaSeconds();
            FVector RightMovement = GetActorRightVector() * MovementVector.X * GetWorld()->GetDeltaSeconds();

            AddMovementInput(ForwardMovement);
            AddMovementInput(RightMovement);

            if (this->GetVelocity().Size() > 0)
            {
                LastMovementDirection = this->GetVelocity().GetSafeNormal();
            }
        }
    }
}


