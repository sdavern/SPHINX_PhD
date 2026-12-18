// Fill out your copyright notice in the Description page of Project Settings.


#include "RuleDialogueBox.h"

URuleDialogueBox::URuleDialogueBox(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{
    
}

void URuleDialogueBox::NativeConstruct()
{
    APlayerController* Instance = GetOwningPlayer();

    if (Instance)
    {
        PCInstance = Cast<ASPHINX_DevPlayerController>(Instance);
        if (PCInstance)
        {
            UE_LOG(LogTemp, Display, TEXT("PC is valid in RuleDialogueBox"));
            APawn* Pawn = PCInstance->GetPawn();
            if (Pawn)
            {
                Avatar = Cast<AAvatar>(Pawn);
                if (Avatar)
                {
                    Avatar->CanMove = false;
                    PCInstance->IsPlayingScene = true;
                    Avatar->DisableInput(PCInstance);
                    UE_LOG(LogTemp, Display, TEXT("Avatar is valid in RuleDialogueBox"));
                }
            }
        }
    }
    SetupButton();
}

void URuleDialogueBox::SetupButton()
{
    NextButton->OnClicked.AddDynamic(this, &URuleDialogueBox::OnButtonClicked);
}

void URuleDialogueBox::OnButtonClicked()
{
    if (PCInstance && Avatar)
    {
        Avatar->CanMove = true;
        PCInstance->IsPlayingScene = false;
        Avatar->EnableInput(PCInstance);
        FInputModeGameOnly InputMode;
        PCInstance->SetInputMode(InputMode);
        PCInstance->bShowMouseCursor = true;
    }
    this->RemoveFromParent();
}

void URuleDialogueBox::ChangeText(UTextBlock* TextBlock, FString NewText)
{
    UE_LOG(LogTemp, Display, TEXT("Change dialogue text called"));
    if (!IsValid(TextBlock) || !TextBlock->IsValidLowLevel())
    {
        UE_LOG(LogTemp, Display, TEXT("DialogueText is null"));
        return;
    }   
        
    TextBlock->SetText(FText::FromString(NewText));
}