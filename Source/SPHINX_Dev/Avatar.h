// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "PaperZDCharacter.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Logging/LogMacros.h"
#include "GameItem.h"
#include "Avatar.generated.h"

class UInputComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

//DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config=Game)
class SPHINX_DEV_API AAvatar : public APaperZDCharacter
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category=Input, meta=(AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

public:

	AAvatar();


protected:

	virtual void BeginPlay() override;

public:	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Components")
    UGameItem* GameItem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	float SpeedModifier = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	float HalvedSpeedModifier = 12.5f;

	FVector LastMovementDirection;

	USpringArmComponent* SpringArm;

	UPROPERTY()
	float ArmZ;

	UPROPERTY()
	AActor* HeldGameItem;

	bool IsHoldingItem = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	bool CanMove = true;

	UPROPERTY()
	FTransform Transform;

	UPROPERTY()
	FVector Location;
	

protected:

	void Move(const FInputActionValue& Value);


protected:

	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

public:	

	virtual void Tick(float DeltaTime) override;



};
