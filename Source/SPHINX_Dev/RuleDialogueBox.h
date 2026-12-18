// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "SPHINX_DevPlayerController.h"
#include "Avatar.h"
#include "RuleDialogueBox.generated.h"


/**
 * 
 */
UCLASS()
class SPHINX_DEV_API URuleDialogueBox : public UUserWidget
{
	GENERATED_BODY()

public:

	URuleDialogueBox(const FObjectInitializer& ObjectInitializer);

	URuleDialogueBox();

	virtual void NativeConstruct() override;

	UFUNCTION()
	void SetupButton();

	UFUNCTION()
	void OnButtonClicked();

	UFUNCTION()
	void ChangeText(UTextBlock* TextBlock, FString NewText);

	UPROPERTY()
	ASPHINX_DevPlayerController* PCInstance;

	UPROPERTY()
	AAvatar* Avatar;

	UPROPERTY(meta = (BindWidget))
	UButton* NextButton;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* DialogueText;
};
