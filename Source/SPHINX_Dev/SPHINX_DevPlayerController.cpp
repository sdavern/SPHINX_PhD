


#include "SPHINX_DevPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "ItemProperty.h"
#include "Slate/SlateBrushAsset.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InventoryButton.h"
#include "RuleDialogueBox.h"
#include "SpawnPoint.h"
#include "PuzzleManager.h"
#include "PaperTileMapActor.h"

ASPHINX_DevPlayerController::ASPHINX_DevPlayerController()
{

}

void ASPHINX_DevPlayerController::BeginPlay()
{
	Super::BeginPlay();
	AssignPlayer();
    AssignInventoryManager();
    PMInstance = APuzzleManager::GetInstance();
    bShowMouseCursor = true; 
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;

    SetupNamesArray();

    

}

void ASPHINX_DevPlayerController::AssignPlayer()
{
	TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Player"), FoundActors);
    if (FoundActors.Num() > 0)
    {
        AActor* FoundActor = FoundActors[0];
        AAvatar* Avatar = Cast<AAvatar>(FoundActor);
        if (Avatar)
        {
            ActivePlayer = Avatar;
        }
            
    }
}

void ASPHINX_DevPlayerController::AssignInventoryManager()
{
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("InventoryManager"), FoundActors);
    if (FoundActors.Num() > 0)
    {
        AActor* FoundActor = FoundActors[0];
        AInventoryManager* IM = Cast<AInventoryManager>(FoundActor);
        if (IM)
        {
            InventoryManager = IM;
        }
    }
}

void ASPHINX_DevPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
    InputComponent->BindAction("LeftClick", IE_Pressed, this, &ASPHINX_DevPlayerController::OnLeftMouseDown);
	UE_LOG(LogTemp, Display, TEXT("LeftClick bound to mouse."));

    InputComponent->BindAction("RightClick", IE_Pressed, this, &ASPHINX_DevPlayerController::OnRightMouseDown);
	UE_LOG(LogTemp, Display, TEXT("RightClick bound to mouse."));

    /* InputComponent->BindAction("Space", IE_Pressed, this, &ASPHINX_DevPlayerController::OnSpaceDown);
    UE_LOG(LogTemp, Display, TEXT("Space bound to key")); */

    InputComponent->BindAction("InventoryOne", IE_Pressed, this, &ASPHINX_DevPlayerController::OnOneDown);
    UE_LOG(LogTemp, Display, TEXT("One bound to key"));


    
}

void ASPHINX_DevPlayerController::OnSpaceDown()
{
    UE_LOG(LogTemp, Display, TEXT("Space"));
    
}

void ASPHINX_DevPlayerController::OnRightMouseDown()
{
    UE_LOG(LogTemp, Display, TEXT("Right mouse has been clicked"));
}

void ASPHINX_DevPlayerController::OnLeftMouseDown()
{
	UE_LOG(LogTemp, Display, TEXT("Left mouse has been clicked!"));
    if (IsPlayingScene)
    {
        UE_LOG(LogTemp, Display, TEXT("Is Playing Scene while left mouse down"));
        return;
    }

    if (!ActivePlayer)
    {
        return;
    }

    //UPuzzlePoint* PP = NewObject<UPuzzlePoint>(this, UPuzzlePoint::StaticClass());

    if (ActivePlayer->IsHoldingItem && ActivePlayer->HeldGameItem)
    {
        if (!InventoryOpen)
        {
            if (PerformCursorTrace())
            {
                CreateActionMenu();
                HitGameItem->OnGameItemClicked(ActionMenu);
                return;
            }
            else
            {
                UGameItem* GameItem = Cast<UGameItem>(ActivePlayer->HeldGameItem->GetComponentByClass(UGameItem::StaticClass()));
                HitGameItem = GameItem;
                CreateActionMenu();
                HitGameItem->OnGameItemClicked(ActionMenu);
                ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Drop"));
                return;
            }
        }
    }

	else if (PerformCursorTrace())
    {
        UE_LOG(LogTemp, Display, TEXT("GeoSweep = true"));
        CreateActionMenu();
        if (ActionMenu)
        {
            HitGameItem->OnGameItemClicked(ActionMenu);
        }
        
        if (ActionMenu->ActionText)
        {
            UE_LOG(LogTemp, Error, TEXT("ActionText is valid from menu"));
        }
        return;
    }

    
}


bool ASPHINX_DevPlayerController::PerformGeoSweep()
{
    if (!ActivePlayer) return false;

    FVector Start = ActivePlayer->GetActorLocation();
    FVector End = Start + 0.01f;//FVector(Direction.X, Direction.Y, 0) * MaxGrabDistance;
    
    
    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(ActivePlayer);

    FCollisionShape Sphere = FCollisionShape::MakeSphere(GrabRadius);
    bool bHit = GetWorld()->SweepSingleByChannel(HitResult, Start, End, FQuat::Identity, ECC_GameTraceChannel2, Sphere, QueryParams);

    if (bHit && HitResult.GetActor() != nullptr)
    {
        //DrawDebugSphere(GetWorld(), Start, GrabRadius, 32, FColor::Blue, false, 5.0f);

        AInitNPC* InitNPC = Cast<AInitNPC>(HitResult.GetActor());
        if (InitNPC)
        {
            UE_LOG(LogTemp, Display, TEXT("Cast to InitNPC succeeded"));
            NPCIsHit = true;
            HitGameItem = HitResult.GetActor()->FindComponentByClass<UGameItem>();

            if (InitNPC->OwningPP && InitNPC->OwningPP->MainGoal)
            {
                UE_LOG(LogTemp, Display, TEXT("MainGoal is %s"), *InitNPC->OwningPP->MainGoal->ToString());
            }

            if (HitGameItem)
            {
                UE_LOG(LogTemp, Display, TEXT("%s clicked on!"), *HitGameItem->Name);
                InventoryManager->HitGameItem = HitGameItem;
                HitInitNPC = InitNPC;
                return true;
            }
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("Cast to InitNPC failed"));
            NPCIsHit = false;
            HitGameItem = HitResult.GetActor()->FindComponentByClass<UGameItem>();
            if (HitGameItem)
            {
                UE_LOG(LogTemp, Display, TEXT("%s clicked on!"), *HitGameItem->Name);
                InventoryManager->HitGameItem = HitGameItem;
                return true;
            }
            else
            {
                UE_LOG(LogTemp, Display, TEXT("HitGameItem not valid"));
            }
        }

        
    }
    return false; 
}

bool ASPHINX_DevPlayerController::PerformCursorTrace()
{
    if (IsPlayingScene) return false;
    FVector2D MousePosition;
    if (!GetMousePosition(MousePosition.X, MousePosition.Y)) return false;

    FVector WorldLocation, WorldDirection;
    if (DeprojectScreenPositionToWorld(MousePosition.X, MousePosition.Y, WorldLocation, WorldDirection))
    {
        FVector TraceStart = WorldLocation;
        FVector TraceEnd = WorldLocation + (WorldDirection * 10000.0f);

        FHitResult HitResult;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(ActivePlayer);
        for (TActorIterator<APaperTileMapActor> It(GetWorld()); It; ++It)
        {
            Params.AddIgnoredActor(*It);
        }

        FCollisionShape Sphere = FCollisionShape::MakeSphere(5.0f);
        bool bHit = GetWorld()->SweepSingleByChannel(HitResult, TraceStart, TraceEnd, FQuat::Identity, ECC_GameTraceChannel2, Sphere, Params);


        //bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, Params);

        if (bHit && HitResult.GetActor() != nullptr)
        {
            FString ActorName = HitResult.GetActor() ? HitResult.GetActor()->GetName() : TEXT("None");
            UE_LOG(LogTemp, Display, TEXT("Hit Actor: %s"), *ActorName);

            //DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 5.0f, 32, FColor::Blue, false, 100.0f);
            AInitNPC* InitNPC = Cast<AInitNPC>(HitResult.GetActor());
            if (InitNPC)
            {
                UE_LOG(LogTemp, Display, TEXT("Cast to InitNPC succeeded"));
                NPCIsHit = true;
                HitGameItem = HitResult.GetActor()->FindComponentByClass<UGameItem>();

                if (InitNPC->OwningPP && InitNPC->OwningPP->MainGoal)
                {
                    UE_LOG(LogTemp, Display, TEXT("MainGoal is %s"), *InitNPC->OwningPP->MainGoal->ToString());
                }

                if (HitGameItem)
                {
                    UE_LOG(LogTemp, Display, TEXT("%s clicked on!"), *HitGameItem->Name);
                    InventoryManager->HitGameItem = HitGameItem;
                    HitInitNPC = InitNPC;
                    return true;
                }
            }
            else
            {
                UE_LOG(LogTemp, Display, TEXT("Cast to InitNPC failed"));
                NPCIsHit = false;
                HitGameItem = HitResult.GetActor()->FindComponentByClass<UGameItem>();
                if (HitGameItem)
                {
                    UE_LOG(LogTemp, Display, TEXT("%s clicked on!"), *HitGameItem->Name);
                    InventoryManager->HitGameItem = HitGameItem;
                    return true;
                }
            }
        }
    }
    return false;
}

void ASPHINX_DevPlayerController::GrabGameItem(UGameItem* GameItem)
{
    /* UE_LOG(LogTemp, Display, TEXT("GrabGameItemCalled"));
    if (GrabSoundCue)
    {
        FVector Location = FVector(0.0f, 0.0f, 0.0f);
        UGameplayStatics::PlaySoundAtLocation(this, GrabSoundCue, Location);
    } */

    if (GameItem)
    {
        if (ActivePlayer->IsHoldingItem)
        {
            UE_LOG(LogTemp, Display, TEXT("Player is already holding item"));
            //open menu and allow for inspection, add to inventory or swap item in hand to new item by sending old item to inventory
        }
        else
        {
            AActor* GameItemBP = GameItem->GetOwner();

            DisableCollisionForActor(GameItemBP);
  
            GameItemBP->AttachToComponent(ActivePlayer->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
            FVector RelativeLocation = FVector(20.0f, 0.0f, 0.0f);
            GameItemBP->SetActorRelativeLocation(RelativeLocation);
            ActivePlayer->HeldGameItem = GameItemBP;
            ActivePlayer->IsHoldingItem = true;
            InventoryManager->SelectedItem = GameItem;
            SelectedGameItem = GameItem;

            
        }
    }
    UE_LOG(LogTemp, Display, TEXT("GrabGameItem: GameItem is not valid"));
    
}

void ASPHINX_DevPlayerController::DisableCollisionForActor(AActor* ActorToDisable)
{
    if (ActorToDisable != nullptr)
    {
        TArray<UPrimitiveComponent*> Components;
        ActorToDisable->GetComponents<UPrimitiveComponent>(Components);

        for (UPrimitiveComponent* Component : Components)
        {
            if (Component != nullptr)
            {
                Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Component->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);

                UE_LOG(LogTemp, Warning, TEXT("Collision disabled for %s"), *Component->GetName());
            }
        }
        UE_LOG(LogTemp, Warning, TEXT("Collision disabled for all components of %s"), *ActorToDisable->GetName());
    }
}

void ASPHINX_DevPlayerController::OnOneDown()
{
    UE_LOG(LogTemp, Display, TEXT("One key pressed!"));
    if (!ActivePlayer)
    {
        return;
    }
    else if (IsPlayingScene)
    {
        return;
    }
    else if (ExitMenuOpen)
    {
        return;
    }
    else if (!InventoryOpen)
    {
        OpenInventoryMenu();
        //PMInstance->PrintAllRules();
    }
    else if (InventoryOpen)
    {
        CloseInventoryMenu();
        //PMInstance->PrintAllRules();
    }
}

void ASPHINX_DevPlayerController::DropGameItem(AActor* GameItemBP)
{
    /* if (DropSoundCue)
    {
        FVector Location = FVector(0.0f, 0.0f, 0.0f);
        UGameplayStatics::PlaySoundAtLocation(this, DropSoundCue, Location);
    } */

    USceneComponent* GameItemRoot = GameItemBP->GetRootComponent();
    GameItemRoot->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

    FVector NewLocation = GameItemRoot->GetComponentLocation() + FVector(10.0f, 0.0f, 0.0f);
    NewLocation.Z = 40.0f;
    GameItemBP->SetActorLocation(NewLocation);

    UPaperSpriteComponent* SpriteComponent = GameItemBP->FindComponentByClass<UPaperSpriteComponent>();
    if (SpriteComponent)
    {
        SpriteComponent->SetVisibility(true);
        SpriteComponent->SetHiddenInGame(false);
        SpriteComponent->MarkRenderStateDirty();
    }

    ActivePlayer->IsHoldingItem = false;
    ActivePlayer->HeldGameItem = nullptr;
    InventoryManager->SelectedItem = nullptr;
    SelectedGameItem = nullptr;

    EnableCollisionForActor(GameItemBP);
}

void ASPHINX_DevPlayerController::EnableCollisionForActor(AActor* ActorToEnable)
{
     if (ActorToEnable != nullptr)
    {
        TArray<UPrimitiveComponent*> Components;
        ActorToEnable->GetComponents<UPrimitiveComponent>(Components);

        for (UPrimitiveComponent* Component : Components)
        {
            if (Component != nullptr)
            {
                Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                Component->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);

                UE_LOG(LogTemp, Warning, TEXT("Collision enabled for %s"), *Component->GetName());
            }
            
        }
        UE_LOG(LogTemp, Warning, TEXT("Collision enabled for all components of %s"), *ActorToEnable->GetName());
    }
}

void ASPHINX_DevPlayerController::SetupHoldButton()
{
    if (ActionMenu && HitGameItem && ActionMenu->HoldButton)
    {   
        ActionMenu->HoldButton->OnClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnHoldButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("HoldButton set up"));
        if (!HitGameItem->DbItem)
        {
            UE_LOG(LogTemp, Display, TEXT("DBItem not valid for %s"), *HitGameItem->Name);
            return;
        }
        /* if (HitGameItem->DbItem->IsStationary)
        {
            ActionMenu->HoldButton->SetIsEnabled(false);
            FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
            ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Too heavy to grab!"));

            UE_LOG(LogTemp, Display, TEXT("IsStationary is true"));

        } */
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton setup falied"));
    }
    

}

void ASPHINX_DevPlayerController::OnHoldButtonClicked()
{
    
    UE_LOG(LogTemp, Display, TEXT("HoldButton clicked"));
    if (HitGameItem)
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem is valid"));
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem is null"));
    }

    if (HitGameItem && !CombineMode)
    {
        CombineMode = true;
        OpenInventoryMenu();
        if (ActionMenu)
        {
            FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
            ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Exit Interact Inventory"));
            ActionMenu->ChangeUpperText(TEXT("Select inventory item to interact"));
            FString WithString = TEXT("with the ") + AddSpacesBeforeCaps(HitGameItem->Name);
            ActionMenu->ChangeLowerText(WithString);
            ActivePlayer->HeldGameItem = HitGameItem->GetOwner();
        }
    }
    else if (HitGameItem && CombineMode)
    {
        UE_LOG(LogTemp, Display, TEXT("CombineMode is true"));
        if (ActionMenu) 
        {
            ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Interact"));
            CloseInventoryMenu();
            InventoryManager->SelectedItem = nullptr;
            ActivePlayer->HeldGameItem = nullptr;
            HitGameItem->OnGameItemClicked(ActionMenu);
            CombineMode = false;
        }
        
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("HoldButton clicked, but no item to grab"));
    }
}




void ASPHINX_DevPlayerController::OnExitButtonClicked()
{
    UE_LOG(LogTemp, Display, TEXT("Exit button clicked!"));
    if (ActionMenu && !InspectOpen /* && ActionMenuOpen */)
    {
        ActionMenu->RemoveFromParent();
        ActionMenu = nullptr;
        

        if (ActivePlayer)
        {
            ActivePlayer->GetCharacterMovement()->StopMovementImmediately();
            ActivePlayer->LastMovementDirection = FVector::ZeroVector;
            ActivePlayer->DisableInput(this);
            ActivePlayer->EnableInput(this);
        }

        
        FInputModeGameOnly InputMode;
        InputMode.SetConsumeCaptureMouseDown(false); 
        SetInputMode(InputMode);
        ActivePlayer->EnableInput(this);
        bShowMouseCursor = true;

        if (APlayerController* PC = Cast<APlayerController>(this))
        {
            PC->SetIgnoreLookInput(false);
            PC->SetIgnoreMoveInput(false);
        }
        ActionMenuOpen = false;
        HitGameItem = nullptr;
        SelectedGameItem = nullptr;
        InventoryManager->HitGameItem = nullptr;
        InventoryManager->SelectedItem = nullptr;
        NPCIsHit = false;
        HitInitNPC = nullptr;
        CombineMode = false;
        InventoryOpen = false;
    }
    if (ActivePlayer)
    {
        ActivePlayer->GetCharacterMovement()->Velocity = FVector::ZeroVector;
        UE_LOG(LogTemp, Display, TEXT("Character velocity set to 0"));
    }
    if (ActivePlayer) ActivePlayer->CanMove = true;
    
}



void ASPHINX_DevPlayerController::OnInventoryButtonClicked()
{
    if (HitGameItem && InventoryManager && HitGameItem->IsNPC && !HitNPC)
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem->IsNPC && !HitNPC"));
        DialogueBox = CreateWidget<UDialogueBox>(this, DialogueBoxClass);
        if (DialogueBox)
        {
            DialogueBox->AddToViewport(0);
            DialogueBox->SetVisibility(ESlateVisibility::Visible);
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Apologise"));

            if (HitGameItem->DbItem)
            {
                DialogueBox->ChangeInspectText(DialogueBox->InspectText, TEXT("'Oi! What do you think you're doing!?!'"));
            }
            InspectOpen = true;
            FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
            ActionMenu->InspectButton->SetIsEnabled(false);
            ActionMenu->InspectText->SetColorAndOpacity(NewColor);
            ActionMenu->ExitButton->SetIsEnabled(false);
            ActionMenu->ExitText->SetColorAndOpacity(NewColor);
            ActionMenu->HoldButton->SetIsEnabled(false);
            ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            HitNPC = true;
        }
    }

    else if (HitGameItem && InventoryManager && HitGameItem->IsNPC && HitNPC)
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem && HitNPC"));
        if (DialogueBox)
        {
            DialogueBox->RemoveFromParent();
            DialogueBox = nullptr;
            InspectOpen = false;
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Add to Inventory"));
            FSlateColor NewColor = FSlateColor(FLinearColor(0.0f, 0.011612f, 0.051269f));
            ActionMenu->InspectButton->SetIsEnabled(true);
            ActionMenu->InspectText->SetColorAndOpacity(NewColor);
            ActionMenu->ExitButton->SetIsEnabled(true); 
            ActionMenu->ExitText->SetColorAndOpacity(NewColor);
            ActionMenu->HoldButton->SetIsEnabled(true);
            ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            HitNPC = false;
        }
    }

    else if (HitGameItem && InventoryManager && !HitGameItem->IsNPC && HitGameItem->DbItem && !HitGameItem->DbItem->IsStationary)
    {
        if (!HitGameItem->InInventory && InventoryManager->Inventory.Num() <= 16)
        {
            
            if (HitGameItem->GetOwner() == ActivePlayer->HeldGameItem)
            {
                DropGameItem(ActivePlayer->HeldGameItem); //check if error
                ActivePlayer->HeldGameItem = nullptr;
                ActivePlayer->IsHoldingItem = false;
            }
            InventoryManager->AddItemToInventory(HitGameItem);
            UE_LOG(LogTemp, Display, TEXT("%s added to Inventory"), *HitGameItem->Name);
            HitGameItem->InInventory = true;
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Remove from Inventory"));
            OnExitButtonClicked();
            if (ActionMenu)
            {
                SetupUISprites();
            }
            HitGameItem = nullptr;
        }
        else if (HitGameItem->InInventory)
        {
            InventoryManager->RemoveItemFromInventory(HitGameItem);
            AActor* OwnerActor = HitGameItem->GetOwner();
            EnableCollisionForActor(OwnerActor);
            UE_LOG(LogTemp, Display, TEXT("%s removed from Inventory"), *HitGameItem->Name);
            HitGameItem->InInventory = false;
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Add to Inventory"));
            CloseInventoryMenu();
            OnExitButtonClicked();
            if (ActionMenu)
            {
                UE_LOG(LogTemp, Display, TEXT("SetupUISprites called"));
                SetupUISprites();
            }
        }
    }
}


void ASPHINX_DevPlayerController::OnInspectButtonClicked()
{
    if (HitGameItem && !InspectOpen && ActionMenu)
    {
        DialogueBox = CreateWidget<UDialogueBox>(this, DialogueBoxClass);
        if (DialogueBox)
        {
            DialogueBox->AddToViewport(0);
            DialogueBox->SetVisibility(ESlateVisibility::Visible);
            ActionMenu->ChangeButtonText(ActionMenu->InspectText, TEXT("Exit Inspect"));
            if (HitGameItem->IsNPC || NPCIsHit)
            {
                ActionMenu->ChangeButtonText(ActionMenu->InspectText, TEXT("Leave"));
            }
            if (NPCIsHit)
            {
                UE_LOG(LogTemp, Display, TEXT("NPCIsHit = true (from OnInspect)"));
                if (HitInitNPC)
                {
                    UE_LOG(LogTemp, Display, TEXT("HitInitNPC is valid"));
                    if (HitInitNPC->OwningPP)
                    {
                        UE_LOG(LogTemp, Display, TEXT("HitInitNPC->OwningPP is valid, has %d GoalBPs"), HitInitNPC->OwningPP->PuzzleGoals.Num());
                        if (!HitInitNPC->OwningPP->GoalDialogue.IsEmpty())
                        {
                            UE_LOG(LogTemp, Display, TEXT("GoalDialogue is valid"));
                            DialogueBox->ChangeInspectText(DialogueBox->InspectText, HitInitNPC->OwningPP->GoalDialogue);
                        }
                        else
                        {
                            UE_LOG(LogTemp, Display, TEXT("GoalDialogue is not valid"));
                        }
                    
                    }
                    else
                    {
                        UE_LOG(LogTemp, Display, TEXT("MAINGOAL FROM OWNINGPP IS NOT VALID!!!"));
                    } 
                }
                else
                {
                    UE_LOG(LogTemp, Display, TEXT("Some aspect of NPC check failed in OnInspectButtonClicked"));
                }
            }
            else if (HitGameItem->DbItem)
            {
                UE_LOG(LogTemp, Display, TEXT("INSPECTTEXT: GameItem-> %s, Description is %s"), *HitGameItem->Name, *HitGameItem->DbItem->Description);
                DialogueBox->ChangeInspectText(DialogueBox->InspectText, HitGameItem->DbItem->Description);
            }
            
            FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 

            ActionMenu->ExitText->SetColorAndOpacity(NewColor);
            ActionMenu->ExitButton->SetIsEnabled(false);

            ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            ActionMenu->HoldButton->SetIsEnabled(false);
            
            ActionMenu->AddText->SetColorAndOpacity(NewColor);
            ActionMenu->InventoryButton->SetIsEnabled(false);

            ActionMenu->ActionText->SetColorAndOpacity(NewColor);
            ActionMenu->ActionButton->SetIsEnabled(false);

            for (int i = 0; i <= ActionMenu->ActionButtons.Num() - 1; i++)
            {
                if (i > 0 && ActionMenu->ActionButtons[i] && ActionMenu->ActionButtons[i]->HasRuleLinked)
                {
                    ActionMenu->ActionButtons[i]->ActionText->SetColorAndOpacity(NewColor);
                    ActionMenu->ActionButtons[i]->SetIsEnabled(false);
                }
            }   
            
            InspectOpen = true;
        }
    }
    else if (HitGameItem && InspectOpen && ActionMenu)
    {
        if (DialogueBox)
        {
            DialogueBox->RemoveFromParent();
            DialogueBox = nullptr;
            InspectOpen = false;

            if (HitGameItem->IsNPC || NPCIsHit)
            {
                ActionMenu->ChangeButtonText(ActionMenu->InspectText, TEXT("Talk"));
            }
            else
            {
                ActionMenu->ChangeButtonText(ActionMenu->InspectText, TEXT("Inspect"));
            }

            FSlateColor NewColor = FSlateColor(FLinearColor(0.0f, 0.011612f, 0.051269f)); 
            
            ActionMenu->ExitText->SetColorAndOpacity(NewColor);
            ActionMenu->ExitButton->SetIsEnabled(true);

            ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            ActionMenu->HoldButton->SetIsEnabled(true);

            if (!HitGameItem->IsNPC)
            {
                ActionMenu->AddText->SetColorAndOpacity(NewColor);
                ActionMenu->InventoryButton->SetIsEnabled(true);
            }
            else if (HitGameItem->IsNPC)
            {
                //FSlateColor NewColor1 = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
                //ActionMenu->AddText->SetColorAndOpacity(NewColor1);
                //ActionMenu->InventoryButton->SetIsEnabled(false);
            }

            ActionMenu->AddText->SetColorAndOpacity(NewColor);
            ActionMenu->InventoryButton->SetIsEnabled(true);

            //ActionMenu->ActionText->SetColorAndOpacity(NewColor);
            //ActionMenu->ActionButton->SetIsEnabled(true);

            for (int i = 0; i <= ActionMenu->ActionButtons.Num() - 1; i++)
            {
                if (i >= 0 && ActionMenu->ActionButtons[i] && ActionMenu->ActionButtons[i]->HasRuleLinked)
                {
                    ActionMenu->ActionButtons[i]->ActionText->SetColorAndOpacity(NewColor);
                    ActionMenu->ActionButtons[i]->SetIsEnabled(true);
                }
            }
        }
    }
}


void ASPHINX_DevPlayerController::SetupExitButton()
{
    if (ActionMenu && HitGameItem && ActionMenu->ExitButton)
    {
        ActionMenu->ExitButton->OnClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnExitButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("ExitButton set up"));
        
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("ExitButton setup falied"));
    }
    

}

void ASPHINX_DevPlayerController::SetupInventoryButton()
{
    if (ActionMenu && HitGameItem && ActionMenu->InventoryButton)
    {
        if (InventoryManager->Inventory.Num() == 16 && !HitGameItem->InInventory)
        {
            UE_LOG(LogTemp, Display, TEXT("SETUPINVENTORYBUTTON: Inventory is full"));
            ActionMenu->InventoryButton->SetIsEnabled(false);
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Inventory is full"));
            return;
        }

        if (HitGameItem && HitGameItem->InInventory)
        {
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Remove from Inventory"));   
        }

        ActionMenu->InventoryButton->OnClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnInventoryButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("InventoryButton set up"));
        if (!HitGameItem->DbItem)
        {
            UE_LOG(LogTemp, Display, TEXT("DBItem not valid for %s"), *HitGameItem->Name);
            return;
        }
        if (HitGameItem->DbItem->IsStationary /* || HitGameItem->IsNPC */)
        {
            ActionMenu->InventoryButton->SetIsEnabled(false);
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Can't add to Inventory"));
        }
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("InventoryButton setup falied"));
    }
    

}

void ASPHINX_DevPlayerController::SetupInspectButton()
{
    if (ActionMenu && HitGameItem && ActionMenu->InspectButton)
    {
        if (HitGameItem->IsNPC || NPCIsHit)
        {
            ActionMenu->ChangeButtonText(ActionMenu->InspectText, TEXT("Talk"));
        }
        ActionMenu->InspectButton->OnClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnInspectButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("InspectButton set up"));
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("InspectButton setup falied"));
    }
    

}

void ASPHINX_DevPlayerController::SetupActionMenuButtons()
{
    if (ActionMenu && HitGameItem)
    {
        SetupHoldButton();
        SetupExitButton();
        SetupInventoryButton();
        SetupInspectButton();
    }
}

void ASPHINX_DevPlayerController::OpenInventoryMenu()
{
    if (ActivePlayer) ActivePlayer->CanMove = false;
    if (ActionMenu)
    {
        InventoryOpen = true;
        ActionMenu->ActivateInventoryMenu();
        SetupUISprites();
    }
    else
    {
        ActionMenu = CreateWidget<UActionMenu>(this, ActionMenuClass);

        if (ActionMenu)
        {
            ActionMenu->AddToViewport(1);
            ActionMenu->SetVisibility(ESlateVisibility::Visible);
            ActionMenu->ActivateInventoryMenu();
            ActionMenu->DeactivateActionMenu();
            InventoryOpen = true;
            UE_LOG(LogTemp, Display, TEXT("Opening inventory menu with %d items, AllInventoryImages has %d elements."), InventoryManager->Inventory.Num(), ActionMenu->AllInventoryImages.Num());
            SetupUISprites();
            
        }
    }
    UE_LOG(LogTemp, Display, TEXT("OpenInventory finished"));
}

void ASPHINX_DevPlayerController::CloseInventoryMenu()
{
    if (ActionMenu && InventoryOpen && ActionMenuOpen)
    {
        ActionMenu->DeactivateInventoryMenu();
        InventoryOpen = false;
    }
    else if (ActionMenu && InventoryOpen && !ActionMenuOpen)
    {
        ActionMenu->RemoveFromParent();
        ActionMenu = nullptr;
        InventoryOpen = false;
        if (ActivePlayer) ActivePlayer->CanMove = true;
    }
}

void ASPHINX_DevPlayerController::SetupUISprites()
{
    if (InventoryManager && ActionMenu)
    {
        //ActionMenu->ExitButton->OnClicked.Clear();
        //ActionMenu->ExitButton->OnClicked.AddDynamic(this, &ASPHINX_DevPlayerController::CloseInventoryMenu);
        ClearSprites();
        for (int i = 0; i < InventoryManager->Inventory.Num(); i++)
        {
            UGameItem* Item = InventoryManager->Inventory[i];
            if (Item)
            {
                AActor* SpriteOwner = Item->GetOwner();
                if (SpriteOwner)
                {
                    UPaperSpriteComponent* SpriteComponent = SpriteOwner->FindComponentByClass<UPaperSpriteComponent>();
                    if (SpriteComponent && SpriteComponent->GetSprite())
                    {
                        if (ActionMenu->AllInventoryImages.IsValidIndex(i) && ActionMenu->AllInventoryButtons.IsValidIndex(i) && ActionMenu->AllInventoryImages[i] && ActionMenu->AllInventoryButtons[i])
                        {
                            ActionMenu->AllInventoryImages[i]->SetBrushFromAtlasInterface(SpriteComponent->GetSprite());
                            UE_LOG(LogTemp, Display, TEXT("Setting up sprite button for item %s at index %d"), *Item->Name, i);
                            SetupSpriteButton(ActionMenu->AllInventoryButtons[i]);
                        }
                        else
                        {
                            UE_LOG(LogTemp, Warning, TEXT("Invalid index or null pointer in AllInventoryImages or AllInventoryButtons at index %d"), i);
                        }
                    }
                    else
                    {
                        UE_LOG(LogTemp, Warning, TEXT("SpriteComponent or Sprite is null for item %s"), *Item->Name);
                    }
                }
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("SpriteOwner is null for item %s"), *Item->Name);
                }
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("Item is null at index %d"), i);
            }
        }
    }
}

void ASPHINX_DevPlayerController::SetupSpriteButton(UInventoryButton* Button)
{
    if (ActionMenu && Button)
    {
        Button->OnInventoryButtonClicked.Clear();
        
        Button->OnInventoryButtonClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnSpriteButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("SpriteButton set up for button %s"), *Button->GetName());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SpriteButton setup failed. ActionMenu or Button is null."));
    }
}




FString ASPHINX_DevPlayerController::AddSpacesBeforeCaps(const FString& InString)
{
    FString Result;
    for (int32 i = 0; i < InString.Len(); ++i)
    {
        if (FChar::IsUpper(InString[i]) && i > 0)
        {
            Result += TEXT(" ");
        }
        Result += InString[i];
    }
    return Result;
}

void ASPHINX_DevPlayerController::CreateActionMenu()
{
   /*  if (ClickSoundCue)
    {
        FVector Location = FVector(0.0f, 0.0f, 0.0f);
        UGameplayStatics::PlaySoundAtLocation(this, ClickSoundCue, Location);
    } */
    if (!ActionMenu)
    {
        ActionMenu = CreateWidget<UActionMenu>(this, ActionMenuClass);
    }
    if (ActionMenu)
    {
        ActionMenu->ActivateActionMenu();
        UE_LOG(LogTemp, Display, TEXT("ActionMenu is valid"));
        ActionMenu->AddToViewport(1);
        ActionMenu->SetVisibility(ESlateVisibility::Visible);
        SetupActionMenuButtons();
        FInputModeUIOnly InputMode;
        InputMode.SetWidgetToFocus(ActionMenu->TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(InputMode);
        bShowMouseCursor = true;
        FString ItemCharacterName;
        if (HitGameItem && HitGameItem->IsNPC && HitGameItem->CharacterName.IsEmpty())
        {
            HitGameItem->CharacterName = GetRandomName();
        }

        if (HitGameItem && HitGameItem->IsNPC && !HitGameItem->CharacterName.IsEmpty())
        {
            FString NPCName = HitGameItem->CharacterName;
            FString ItemName = HitGameItem->Name;

            ItemCharacterName = NPCName += TEXT(" -");
            ItemCharacterName = ItemCharacterName += ItemName;

       /*      ItemCharacterName = ItemName += TEXT(" -"); 
            ItemCharacterName = ItemCharacterName += HitGameItem->CharacterName;   */
        }
        
        if (HitGameItem)
        {
            FString ItemName;
            if (HitGameItem->IsNPC)
            {
                ItemName = AddSpacesBeforeCaps(ItemCharacterName);
            }
            else
            {
                ItemName = AddSpacesBeforeCaps(HitGameItem->Name);
            }
  
            ActionMenu->ChangeButtonText(ActionMenu->NameText, ItemName);
            if (HitGameItem->InInventory)
            {
                ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Remove from Inventory"));
            }
            else if (!HitGameItem->InInventory && InventoryManager->Inventory.Num() < 16)
            {
                ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Add to Inventory"));
            }
            else if (!HitGameItem->InInventory && InventoryManager->Inventory.Num() == 16)
            {
                ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Inventory is full"));
            }

            if (SelectedGameItem != HitGameItem && ActivePlayer->IsHoldingItem)
            {
                FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
                ActionMenu->HoldText->SetColorAndOpacity(NewColor);
                ActionMenu->HoldButton->SetIsEnabled(false);
                ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Your hands are full"));
            }
            else
            {
                FSlateColor NewColor = FSlateColor(FLinearColor(0.0f, 0.011612f, 0.051269f));  
                ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            }
                
                //HitGameItem->OnGameItemClicked(ActionMenu, ActionMenu->ActionButton);
                //UE_LOG(LogTemp, Warning, TEXT("OnGameItemClicked called"));
        }
        if (ActivePlayer)
        {
            ActivePlayer->DisableInput(this);
            ActivePlayer->GetCharacterMovement()->Velocity = FVector::ZeroVector;
            ActivePlayer->GetCharacterMovement()->StopMovementImmediately();
            UE_LOG(LogTemp, Display, TEXT("ActivePlayer movement stopped."));
            
        }
        ActionMenuOpen = true; 
            
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("ActionMenu not created"));
    }
    
}

/* void ASPHINX_DevPlayerController::SetupSpriteButton(UInventoryButton* Button)
{
    if (InventoryMenu && Button)
    {
        Button->OnInventoryButtonClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnSpriteButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("SpriteButton set up"));
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("SpriteButton setup falied"));
    }
} */

void ASPHINX_DevPlayerController::OnSpriteButtonClicked(UInventoryButton* Button)
{
    UE_LOG(LogTemp, Display, TEXT("SpriteButton clicked"));
    if (!ActionMenuOpen)
    {
        int ItemIndex = ActionMenu->AllInventoryButtons.Find(Button);
        if (ItemIndex != INDEX_NONE && InventoryManager->Inventory.IsValidIndex(ItemIndex))
        {
            HitGameItem = InventoryManager->Inventory[ItemIndex];
            InventoryManager->HitGameItem = HitGameItem;
            if (HitGameItem)
            {
                CreateActionMenu();
                HitGameItem->OnGameItemClicked(ActionMenu);
            }
        }
    }
    else if (ActionMenuOpen)
    {
        //OnExitButtonClicked();
        int ItemIndex = ActionMenu->AllInventoryButtons.Find(Button);
        if (ItemIndex != INDEX_NONE && InventoryManager->Inventory.IsValidIndex(ItemIndex))
        {
            SelectedGameItem = InventoryManager->Inventory[ItemIndex];
            //if (SpriteItem) UE_LOG(LogTemp, Display, TEXT("SpriteItem = %s"), *SpriteItem->Name);
            if (HitGameItem) UE_LOG(LogTemp, Display, TEXT("HitGameItem = %s"), *HitGameItem->Name);
            if (SelectedGameItem) UE_LOG(LogTemp, Display, TEXT("SelectedGameItem = %s"), *SelectedGameItem->Name);

            if (SelectedGameItem->Name == HitGameItem->Name) return; //solution involves RuleFulfilled


            AInventoryManager* InvInstance = AInventoryManager::GetInstance();
            InvInstance->SelectedItem = SelectedGameItem;
            if (SelectedGameItem)
            {
                if (!ActionMenuOpen) CreateActionMenu();
                if (ActionMenu) SelectedGameItem->OnGameItemClicked(ActionMenu);
            }
        } 
    }
}

void ASPHINX_DevPlayerController::ClearSprites()
{
    UE_LOG(LogTemp, Display, TEXT("ClearSprites called"));
    if (!ActionMenu) return;
    for (UImage* Sprite : ActionMenu->AllInventoryImages)
    {
        if (Sprite && ActionMenu && ActionMenu->DefaultSprite)
        {
            Sprite->SetBrushFromTexture(ActionMenu->DefaultSprite);
        }
    }
}

void ASPHINX_DevPlayerController::SetupNamesArray()
{
    FString RawNames = TEXT("Trout, Boomquifa, Beanus, Hugh, Stephen, Donal, Ritchie, Sardina, Bungus, Beberly, Appaloosa, Elizabreath, Renesmee, Ureah, Phelony, Glamidia, Connoreah, Sassi, Beatus, Ave, Aaric, Abasi, Abra, Acim, Acokae, Adaga, Adalaria, Adela, Adelaide, Adria, Aeacus, Aeda, Aedan, Aedh, Aelroth, Aengus, Aesa, Aestas, Aethanvan, Ahava, Ailsa, Aine, Aissan, Aiyanna, Akan, Alaedda, Alani, Alaqua, Alar, Alaric, Aldaran, Alden, Aldlen, Aleka, Alentar, Aleta, Aleyn, Alima, Aliryan, Alodenaria, Alubrylla, Alvah, Alwngwen, Alzei, Amalia, Amarantha, Amator, Amethystine, Ametisti, Amithrandel, Amoz, Amran, Amras, Amriel, Anadriedith, Anand, Anenseth, Anica, Anila, Annabrissi, Annaver, Annikki, Anorra, Anshan, Antares, Antayuh, Anu, Anuclya, Anwar, Anynd, Apollonia, Ara, Arael, Aran, Arayn, Arda, Ardel, Ardith, Ares, Arethusa, Argyle, Ariadna, Arik, Arla, Arle, Arlen, Arlo, Armyna, Arran, Arrid, Aruna, Arvad, Ashlin, Asmodel, Astera, Astria, Asum, Atlantea, Atli, Attoria, Auberon, Audris, Aulberich, Aural, Aure, Aurea, Aurilla, Aurzel, Avedis, Avila, Aya, Ayenna, Azreel, Azurine, Azurrlyzine, Baasan, Baendario, Bakari, Bakir, Bakluni, Balder, Balin, Baliria, Balor, Baras, Barat, Barclay, Barika, Barth, Basilissa, Basimah, Basl, Batsheva, Baxler, Baylon, Begnar, Beithe, Beladia, Belanduil, Belanus, Belarandel, Belarania, Belil-Galia, Belisma, Belorfindir, Benen, Berobalden, Berobrena, Bertolde, Berylla, Beven, Bibiana, Bilhah, Birbag, Birn, Bjarne, Bleoryn, Blugwyn, Boaz, Bobagyn, Bogrin, Boreal, Borick, Borin, Bornin, Borromeo, Borum, Boscardin, Bourin, Bracken, Bradene, Braelyk, Brandir, Brandt, Breadda, Brear, Brekke, Brenna, Bria, Brielle, Brigitta, Briley, Briliviel, Briniver, Brion, Brona, Bronwyn, Brosina, Bruns, Brwlonna, Brycla, Brydda, Burchard, Byram, Cadathien, Cadiraveth, Cadon, Caedmon, Caedon, Caera, Cai, Caila, Cale, Caleda, Calida, Calinne, Calioril, Caliorith, Calmert, Caloldur, Camber, Camlan, Caniel, Caperica, Caradia, Carimyr, Cathal, Caton, Caval, Caviel, Ce'nedra, Ceara, Cecania, Cedrilith, Celania, Celawien, Celene, Celeniel, Celie, Cella, Celywiel, Cendra, Ceonvan, Cerasmir, Cerdic, Cervus, Cesare, Ch'Tos, Chander, Chandra, Charlana, Chedan, Chereson, Chilian, Ciceron, Ciceron, Cipriana, Ciric, Ciril, Ciryl, Cleindori, Clithena, Cloryan, Clyssa, Coemgen, Colla, Colyer, Comach, Comir, Conall, Corficlya, Corliss, Coviel, Cres, Curcyn, Cuvyan, Cynara, Cyndra, Daaund, Daengwen, Dalaqa, Dalidia, Dalila, Dannos, Danoic, Dareh, Darie, Darius, Dasha, Dasin, De'Dannon, Dedros, Dedry, Delaclya, Delang, Deleril, Delilith, Delodith, Delsin, Deoris, Derka, Deryl, Desta, Destrienna, Detra, Deveryn, Dinnyn, Direwia, Dodda, Doella, Domaris, Donatus, Donyc, Dorleta, Doron, Drennen, Drihe, Drui, Dryden, Duessa, Dwaolle, Dyan, Dylonna, Dymas, Dympna, Eala, Eamon, Earid, Edana, Edlyn, Edon, Edros, Edsel, Egeria, Einar, Eiradyn, Elam, Elan, Elara, Elazar, Elena, Elfan, Elis, Elmas, Elspeth, Elvena, Eorl, Eostre, Erasmus, Eris, Errtu, Esdras, Ettore, Evelina, Ewanne, Falak, Farline, Farnan, Federic, Fedon, Felah, Felan, Felda, Fendarel, Fenna, Fenwell, Ferra, Fertalia, Fhain, Fianna, Ficklin, Finian, Firtillyn, Fisk, Fontenn, Freyne, Frither, Fulco, Futch, Fyr, Gadar, Gael, Gaelyn, Gaetano, Gagnard, Galina, Galladrelle, Ganya, Gar, Gareth, Garfin, Garlen, Garon, Gavril, Gensul, Gerlac, Gharial, Giren, Gita, Gleb, Glodd, Godric, Gorren, Graffeo, Granla, Griselda, Grond, Gunda, Gusta, Guyon, Gwenora, Halian, Haran, Harouan, Haroun, Herrick, Hillel, Hollsfyr, Hulyn, Icarens, Idio, Idriel, Ilsa, Imola, Indigox, Ioreth, Iorlas, Irenaeus, Irisun, Isarma, Ishan, Ismenia, Isoud, Issachar, Ivee, Iyls, Jacobis, Jatsing, Javan, Jayin, Jehana, Jelazar, Jerana, Joest, Joram, Jylsyn, Jyre, Jysn, Kaal, Kahl, Kalea, Kalliope, Kalmert, Kana, Kateri, Kazimir, Khari, Khoury, Kilian, Kimas, Kira, Knute, Kohath, Kolbe, Kurik, Kyri, Kyros, Lailah, Lalo, Lam, Landericus, Landreth, Laran, Lareth, Larris, Laserian, Latis, Lavno, Lawren, Leal, Ledda, Lemuel, Lenon, Leslea, Lessa, Lewk, Lida, Lilennan, Linden, Lindis, Linye, Lipra, Liriel, Lissi, Litonya, Livana, Llyr, Loftose, Lona, Lonna, Lorna, Loska, Lothar, Lovil, Lucyna, Luneau, Lupinelle, Lur, Lydara, Lynara, Lyndell, Lyondri, Lys, Lythrana, Maegyn, Mahea, Malakh, Maleeva, Malenia, Mallina, Malu, Maran, Marek, Marelda, Mari, Marja, Marjani, Marluk, Marsiela, Marya, Maryna, Maryrt, Masud, Matz, Maya, Mealla, Meda, Medard, Megara, Melora, Menard, Merari, Merici, Merie, Merkarr, Meru, Methvin, Mhari, Miach, Micail, Milana, Mirella, Miri, Mita, Moana, Moira, Molena, Mollana, Molua, Montanus, Mornae, Morven, Murdad, Mytch, Nadim, Nadira, Nael, Nahash, Nairi, Nalan, Nalani, Nara, Naylor, Neala, Nelda, Nepala, Nepalene, Nepalenia, Neri, Nerissa, Nesmin, Nessa, Neti, Nia, Niall, Nickens, Nimue, Niniane, Nion, Nishan, Noelani, Noir, Noita, Noldor, Noria, Nuin, Numa, Nydia, Nysa, Nystul, Octavienne, Odo, Odyssa, Olander, Oliana, Olund, Onceper, Onora, Orain, Oran, Orda, Orro, Orsa, Ostler, Ovril, Owaen, Padraic, Paola, Parli, Parnan, Peimur, Peldrol, Pemion, Penwell, Perin, Peroippi, Petipa, Petyr, Phalanx, Phares, Pharis, Phenna, Pieria, Pil-Galdur, Pillyn, Pionia, Porfiriand, Porras, Porron, Portia, Prydn, Pundil, Pwyll, Q'yn, Quell, Quercus, Querellan, Quesar, Qui, Qurt, Qwin, Rafe, Ragas, Raina, Raisa, Raissa, Rama, Rana, Rankin, Rannos, Ravanna, Raynele, Reiles, Reine, Remi, Reorden, Revan, Rey, Reyes, Reytyn, Rhian, Rhodar, Rhodri, Rhydon, Rian, Ricca, Riona, Risthore, Roin, Roldan, Rolron, Ronaut, Ronena, Rouen, Roya, Ruel, Rura, Rurik, Ruskin, Ruyln, Ryen, Ryland, Sabis, Sadiki, Safia, Sagus, Samarya, Sanra, Sanura, Sarai, Saran, Sarea, Sari, Sarondel, Saryce, Sava, Sawren, Scarletta, Scoe, Secunda, Sedanta, Selden, Septh, Sere, Setty, Sevaunne, Shileenia, Shurin, Shyr, Sidan, Sidele, Simchel, Siran, Smert, Soavan, Souen, Sudi, Sumerelle, Sunniva, Sydel, Synan, Synana, Taegon, Taggart, Taima, Talanthas, Talia, Talina, Tamesis, Tamif, Tamit, Tamon, Taras, Tatiana, Tavish, Tayenna, Teilo, Telyn, Tenerus, Terah, Tesslla, Tevya, Thana, Thao, Thax, Thyra, Timas, Tizrah, Tola, Tomasa, Tor, Torias, Torin, Torm, Torrena, Torval, Trask, Trenuh, Treva, Tudo, Tulie, Turin, Tuvessa, Tynan, Tynana, Tyre, Uexes, Ula, Ulf, Undine, Uriana, Ursa, Ursola, Vadin, Vagir, Vaira, Valerius, Valgon, Vanya, Varas, Varonka, Vasanni, Vasilis, Velunan, Vena, Verlan, Veronka, Vidania, Vidar, Vidonia, Vittoria, Vivy, Volund, Vordai, Vrida, Waggane, Warel, Wesmenia, Wethia, Weyn, Wilan, Wilda, Wilone, Winne, Wolen, Wylln, Wynennan, Wyrt, Zagir, Zahra, Zaida, Zaira, Zaroun, Zayin, Zekklan, Zeklanc, Zelig, Zenvenna, Zerah, Zert, Zeva, Zhenchan, Zhenpan, Zicca, Zillah, Zinth, Ziven, Zoeta");

    RawNames.ParseIntoArray(Names, TEXT(","), true);

    for (FString& Name : Names)
    {
        Name = Name.TrimStartAndEnd();
    }
}

FString ASPHINX_DevPlayerController::GetRandomName()
{
    if (Names.Num() == 0)
    {
        Names = NamesBackup;
    }
    int32 RandNumber = FMath::RandRange(0, Names.Num() - 1);
    FString ChosenName = Names[RandNumber];
    Names.Remove(ChosenName);
    return ChosenName;
}


/* 
void ASPHINX_DevPlayerController::SetupActionButton()
{
    if (ActionMenu && HitGameItem && ActionMenu->ActionButton)
    {
        //Change ActionText to Rule->Action
        ActionMenu->ActionButton->OnClicked.AddDynamic(this, &ASPHINX_DevPlayerController::OnActionButtonClicked);
        UE_LOG(LogTemp, Display, TEXT("ActionButton set up"));
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("ActionButton setup falied"));
    }
    

}
 */
/* void ASPHINX_DevPlayerController::OnActionButtonClicked()
{
    if (HitGameItem)
    {
        UE_LOG(LogTemp, Display, TEXT("Action button clicked!"));
        //HitGameItem->OnGameItemClicked(ActionMenuContent, ButtonPrefab, ActionHeader);
    }
} */

/* void ASPHINX_DevPlayerController::OnHoldButtonClicked()
{
    
    UE_LOG(LogTemp, Display, TEXT("HoldButton clicked"));
    if (HitGameItem)
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem is valid"));
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem is null"));
    }
 */



    /* if (HitGameItem->IsNPC && !HitNPC)
    {
        //needs to create action buttons
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem->IsNPC && !HitNPC"));
        DialogueBox = CreateWidget<UDialogueBox>(this, DialogueBoxClass);
        if (DialogueBox)
        {
            DialogueBox->AddToViewport(1);
            DialogueBox->SetVisibility(ESlateVisibility::Visible);
            ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Apologise"));

            if (HitGameItem->DbItem)
            {
                DialogueBox->ChangeInspectText(DialogueBox->InspectText, TEXT("'Oi! What do you think you're doing!?!'"));
            }
            InspectOpen = true;
            FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
            ActionMenu->InspectButton->SetIsEnabled(false);
            ActionMenu->InspectText->SetColorAndOpacity(NewColor);
            ActionMenu->ExitButton->SetIsEnabled(false);
            ActionMenu->ExitText->SetColorAndOpacity(NewColor);
            HitNPC = true;
        }
    }
    else if (HitGameItem && HitNPC)
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: HitGameItem && HitNPC"));
        if (DialogueBox)
        {
            DialogueBox->RemoveFromParent();
            DialogueBox = nullptr;
            InspectOpen = false;
            ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Interact"));
            FSlateColor NewColor = FSlateColor(FLinearColor(0.0f, 0.011612f, 0.051269f));
            ActionMenu->InspectButton->SetIsEnabled(true);
            ActionMenu->InspectText->SetColorAndOpacity(NewColor);
            ActionMenu->ExitButton->SetIsEnabled(true); 
            ActionMenu->ExitText->SetColorAndOpacity(NewColor);
            HitNPC = false;
        }
    }
    else if (ActivePlayer->IsHoldingItem && HitGameItem != SelectedGameItem)
    {
        UE_LOG(LogTemp, Display, TEXT("HoldButton: Already holding item"));
    } */

   /*  if (HitGameItem && !ActivePlayer->IsHoldingItem)
    {
        CombineMode = true;
        OpenInventoryMenu();
        if (ActionMenu)
        {
            FSlateColor NewColor = FSlateColor(FLinearColor(0.652479f, 0.662771f, 0.697917f)); 
            //ActionMenu->HoldText->SetColorAndOpacity(NewColor);
            ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Combine"));
            ActionMenu->ChangeUpperText(TEXT("Select inventory item to interact"));
            ActionMenu->ChangeLowerText((TEXT("with the %s."), *HitGameItem->Name));
        } */
        



        /* if (HitGameItem->InInventory && InventoryManager && InventoryMenu)
        {
            InventoryManager->RemoveItemFromInventory(HitGameItem);
            HitGameItem->InInventory = false;
            UE_LOG(LogTemp, Display, TEXT("ONHOLDBUTTONCLICKED: Calling ChangeButtonText"));
            ActionMenu->ChangeButtonText(ActionMenu->AddText, TEXT("Add to Inventory"));
            UE_LOG(LogTemp, Display, TEXT("ONHOLDBUTTONCLICKED: Calling SetupUISprites"));
            SetupUISprites();
            UE_LOG(LogTemp, Display, TEXT("ONHOLDBUTTONCLICKED: Calling CloseInventoryMenu"));
            CloseInventoryMenu();
        } */
        /* GrabGameItem(HitGameItem);
        UE_LOG(LogTemp, Display, TEXT("%s grabbed!"), *HitGameItem->Name); */
        //if (/*ActivePlayer->IsHoldingItem &&*/ ActionMenu) 
        //{
            //FSlateColor NewColor = FSlateColor(FLinearColor(0.0f, 0.011612f, 0.051269f)); 
            //ActionMenu->HoldText->SetColorAndOpacity(NewColor);
       // }
 //   }
  //  else if (HitGameItem /*&& ActivePlayer->HeldGameItem*/)
  //  {
        //DropGameItem(ActivePlayer->HeldGameItem);
        //UE_LOG(LogTemp, Display, TEXT("%s dropped!"), *HitGameItem->Name);
      //  if (/*!ActivePlayer->IsHoldingItem &&*/ ActionMenu) 
      //  {
       //     ActionMenu->ChangeButtonText(ActionMenu->HoldText, TEXT("Combine"));
       // }
      //  CloseInventoryMenu();
     //   CombineMode = false;
  //  }
  //  else
  //  {
  //      UE_LOG(LogTemp, Warning, TEXT("HoldButton clicked, but no item to grab"));
  //  }
//}