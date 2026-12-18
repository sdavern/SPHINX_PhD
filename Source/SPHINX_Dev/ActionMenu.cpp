// Fill out your copyright notice in the Description page of Project Settings.


#include "ActionMenu.h"
#include "SPHINX_DevPlayerController.h"


UActionMenu::UActionMenu(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    AllInventoryButtons.SetNum(16);
    AllInventoryImages.SetNum(16);
    
}

void UActionMenu::NativeConstruct()
{
    Super::NativeConstruct();
    BackBottomTransform = BackBottom->GetRenderTransform();
    SetupUI();
    ActionButtons.SetNum(8);

    ActionButtons[0] = ActionButton;
    ActionButtons[1] = ActionButton_1;
    ActionButtons[2] = ActionButton_2;
    ActionButtons[3] = ActionButton_3;
    ActionButtons[4] = ActionButton_4;
    ActionButtons[5] = ActionButton_5;
    ActionButtons[6] = ActionButton_6;
    ActionButtons[7] = ActionButton_7;

    ActionButtons[0]->ActionText = ActionText;
    ActionButtons[1]->ActionText = ActionText_1;
    ActionButtons[2]->ActionText = ActionText_2;
    ActionButtons[3]->ActionText = ActionText_3;
    ActionButtons[4]->ActionText = ActionText_4;
    ActionButtons[5]->ActionText = ActionText_5;
    ActionButtons[6]->ActionText = ActionText_6;
    ActionButtons[7]->ActionText = ActionText_7;
    
    FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
    ActionButton->SetIsEnabled(false);
    ActionText->SetColorAndOpacity(NewColor);

    DeactivateInventoryMenu();
    //DeactivateActionMenu();
    BackBottomTransform = BackBottom->GetRenderTransform();
}

void UActionMenu::ChangeButtonText(UTextBlock* ButtonText, const FString& NewText)
{
    UE_LOG(LogTemp, Display, TEXT("ChangeButtonText called, trying to change text to %s"), *NewText);
    if (ButtonText)
    {
        ButtonText->SetText(FText::FromString(NewText));
    }
}

void UActionMenu::ChangeLowerText(const FString& NewText)
{
    if (LowerText)
    {
        LowerText->SetText(FText::FromString(NewText));
    }
}

void UActionMenu::ChangeUpperText(const FString& NewText)
{
    if (UpperText)
    {
        UpperText->SetText(FText::FromString(NewText));
    }
}

void UActionMenu::ActivateInventoryMenu()
{
    if (Background) Background->SetOpacity(1.0);
    if (UpperText) UpperText->SetOpacity(1.0);
    if (LowerText) LowerText->SetOpacity(1.0);

    for (UImage* Image : AllInventoryImages)
    {
        if (Image) Image->SetOpacity(1.0);
    }

    for (UInventoryButton* IB : AllInventoryButtons)
    {
        if (IB) IB->SetIsEnabled(true);
    }
}

void UActionMenu::DeactivateInventoryMenu()
{
    if (Background) Background->SetOpacity(0.0);
    if (UpperText) UpperText->SetOpacity(0.0);
    if (LowerText) LowerText->SetOpacity(0.0);

    for (UImage* Image : AllInventoryImages)
    {
        if (Image) Image->SetOpacity(0.0);
    }

    for (UInventoryButton* IB : AllInventoryButtons)
    {
        if (IB) IB->SetIsEnabled(false);
    }
}

void UActionMenu::SetupUI()
{
    AllInventoryButtons[0] = IB1;
    AllInventoryButtons[1] = IB2;
    AllInventoryButtons[2] = IB3;
    AllInventoryButtons[3] = IB4;
    AllInventoryButtons[4] = IB5;
    AllInventoryButtons[5] = IB6;
    AllInventoryButtons[6] = IB7;
    AllInventoryButtons[7] = IB8;
    AllInventoryButtons[8] = IB9;
    AllInventoryButtons[9] = IB10;
    AllInventoryButtons[10] = IB11;
    AllInventoryButtons[11] = IB12;
    AllInventoryButtons[12] = IB13;
    AllInventoryButtons[13] = IB14;
    AllInventoryButtons[14] = IB15;
    AllInventoryButtons[15] = IB16;
    
    AllInventoryImages[0] = IB1_Image;
    AllInventoryImages[1] = IB2_Image;
    AllInventoryImages[2] = IB3_Image;
    AllInventoryImages[3] = IB4_Image;
    AllInventoryImages[4] = IB5_Image;
    AllInventoryImages[5] = IB6_Image;
    AllInventoryImages[6] = IB7_Image;
    AllInventoryImages[7] = IB8_Image;
    AllInventoryImages[8] = IB9_Image;
    AllInventoryImages[9] = IB10_Image;
    AllInventoryImages[10] = IB11_Image;
    AllInventoryImages[11] = IB12_Image;
    AllInventoryImages[12] = IB13_Image;
    AllInventoryImages[13] = IB14_Image;
    AllInventoryImages[14] = IB15_Image;
    AllInventoryImages[15] = IB16_Image;

    for (UImage* Sprite : AllInventoryImages)
    {
        if (Sprite) Sprite->SetOpacity(0.0);
    }

    
}

void UActionMenu::ActivateActionMenu()
{
    if (BackBottom) BackBottom->SetOpacity(1.0);
    if (BackMiddle) BackMiddle->SetOpacity(1.0);
    if (BackTop) BackTop->SetOpacity(1.0);
    if (Image_0) Image_0->SetOpacity(1.0);
    if (Image_2) Image_2->SetOpacity(1.0);
    if (Image_3) Image_3->SetOpacity(1.0);

    if (ButtonGrid)
    {
        if (ButtonGrid->GetRenderOpacity() == 0.0) ButtonGrid->SetRenderOpacity(1.0);
    }

    if (HoldButton) HoldButton->SetIsEnabled(true);
    if (InspectButton) InspectButton->SetIsEnabled(true);
    if (InventoryButton) InventoryButton->SetIsEnabled(true);
    if (ExitButton) ExitButton->SetIsEnabled(true);

    if (InspectText) InspectText->SetOpacity(1.0);
    if (ExitText) ExitText->SetOpacity(1.0);
    if (NameText) NameText->SetOpacity(1.0);
    if (AddText) AddText->SetOpacity(1.0);
    if (HoldText) HoldText->SetOpacity(1.0);
    
  /*   if (ActionButton) ActionButton->SetIsEnabled(true);
    if (ActionButton_1) ActionButton_1->SetIsEnabled(true);
    if (ActionButton_2) ActionButton_2->SetIsEnabled(true);
    if (ActionButton_3) ActionButton_3->SetIsEnabled(true);
 */
    if (ActionText) ActionText->SetOpacity(1.0);
    /* if (ActionText_1) ActionText_1->SetOpacity(1.0);
    if (ActionText_2) ActionText_2->SetOpacity(1.0);
    if (ActionText_3) ActionText_3->SetOpacity(1.0); */
      
}

void UActionMenu::DeactivateActionMenu()
{
    if (BackBottom) BackBottom->SetOpacity(0.0);
    if (BackMiddle) BackMiddle->SetOpacity(0.0);
    if (BackTop) BackTop->SetOpacity(0.0);
    if (Image_0) Image_0->SetOpacity(0.0);
    if (Image_2) Image_2->SetOpacity(0.0);
    if (Image_3) Image_3->SetOpacity(0.0);
    if (ButtonGrid) ButtonGrid->SetRenderOpacity(0.0);

    if (HoldButton) HoldButton->SetIsEnabled(false);
    if (InspectButton) InspectButton->SetIsEnabled(false);
    if (InventoryButton) InventoryButton->SetIsEnabled(false);
    if (ExitButton) ExitButton->SetIsEnabled(false);

    if (InspectText) InspectText->SetOpacity(0.0);
    if (ExitText) ExitText->SetOpacity(0.0);
    if (NameText) NameText->SetOpacity(0.0);
    if (AddText) AddText->SetOpacity(0.0);
    if (HoldText) HoldText->SetOpacity(0.0);
    
    if (ActionButton) ActionButton->SetIsEnabled(false);
    if (ActionButton_1) ActionButton_1->SetIsEnabled(false);
    if (ActionButton_2) ActionButton_2->SetIsEnabled(false);
    if (ActionButton_3) ActionButton_3->SetIsEnabled(false);
    if (ActionButton_4) ActionButton_4->SetIsEnabled(false);
    if (ActionButton_5) ActionButton_5->SetIsEnabled(false);
    if (ActionButton_6) ActionButton_6->SetIsEnabled(false);
    if (ActionButton_7) ActionButton_7->SetIsEnabled(false);

    if (ActionText) ActionText->SetOpacity(0.0);
    if (ActionText_1) ActionText_1->SetOpacity(0.0);
    if (ActionText_2) ActionText_2->SetOpacity(0.0);
    if (ActionText_3) ActionText_3->SetOpacity(0.0);
    if (ActionText_4) ActionText_4->SetOpacity(0.0);
    if (ActionText_5) ActionText_5->SetOpacity(0.0);
    if (ActionText_6) ActionText_6->SetOpacity(0.0);
    if (ActionText_7) ActionText_7->SetOpacity(0.0);
}

void UActionMenu::RefreshBackBottom(int32 ButtonRules)
{
    UE_LOG(LogTemp, Display, TEXT("ACTIONMENU: Refresh called with %d rules"), ButtonRules);

    FVector2D ZeroPosition = FVector2D(0, 0);
    BackBottomTransform.Translation = ZeroPosition;

    if (ButtonRules == 0)
    {
        BackBottom->SetRenderTransform(BackBottomTransform);
    }
    else
    {
        float AddedY = (ButtonRules - 1) * 81;
        FVector2D NewPosition = FVector2D(BackBottomTransform.Translation.X, BackBottomTransform.Translation.Y + AddedY);
	    BackBottomTransform.Translation = NewPosition;
	    BackBottom->SetRenderTransform(BackBottomTransform);
    }
    
}