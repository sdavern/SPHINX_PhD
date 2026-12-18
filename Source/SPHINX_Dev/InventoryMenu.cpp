// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryMenu.h"
#include "SPHINX_DevPlayerController.h"

UInventoryMenu::UInventoryMenu(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    AllButtons.SetNum(16);
    AllImages.SetNum(16);
    
}

void UInventoryMenu::NativeConstruct()
{
    Super::NativeConstruct();
    SetupUI();
    UE_LOG(LogTemp, Warning, TEXT("AllImages has %d elements"), AllImages.Num());
    for (int i = 0; i < AllImages.Num() - 1; i++)
    {
        if (AllImages[i])
        {
            UE_LOG(LogTemp, Warning, TEXT("Image %d is valid"), i);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("Image %d is NULL"), i);
        }
    }
    
}

void UInventoryMenu::SetupUI()
{
    AllButtons[0] = IB1;
    AllButtons[1] = IB2;
    AllButtons[2] = IB3;
    AllButtons[3] = IB4;
    AllButtons[4] = IB5;
    AllButtons[5] = IB6;
    AllButtons[6] = IB7;
    AllButtons[7] = IB8;
    AllButtons[8] = IB9;
    AllButtons[9] = IB10;
    AllButtons[10] = IB11;
    AllButtons[11] = IB12;
    AllButtons[12] = IB13;
    AllButtons[13] = IB14;
    AllButtons[14] = IB15;
    AllButtons[15] = IB16;
    
    AllImages[0] = IB1_Image;
    AllImages[1] = IB2_Image;
    AllImages[2] = IB3_Image;
    AllImages[3] = IB4_Image;
    AllImages[4] = IB5_Image;
    AllImages[5] = IB6_Image;
    AllImages[6] = IB7_Image;
    AllImages[7] = IB8_Image;
    AllImages[8] = IB9_Image;
    AllImages[9] = IB10_Image;
    AllImages[10] = IB11_Image;
    AllImages[11] = IB12_Image;
    AllImages[12] = IB13_Image;
    AllImages[13] = IB14_Image;
    AllImages[14] = IB15_Image;
    AllImages[15] = IB16_Image;

}

void UInventoryMenu::ChangeLowerText(const FString& NewText)
{
    if (LowerText)
    {
        LowerText->SetText(FText::FromString(NewText));
    }
}

void UInventoryMenu::ChangeUpperText(const FString& NewText)
{
    if (UpperText)
    {
        UpperText->SetText(FText::FromString(NewText));
    }
}