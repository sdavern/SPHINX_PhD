// Fill out your copyright notice in the Description page of Project Settings.


#include "PuzzleManager.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "GameItem.h"
#include "Avatar.h"
#include "Generator.h"
#include "InventoryManager.h"
#include "GamePuzzlePoint.h"
#include "PuzzlePoint.h"
#include "SpawnPoint.h"
#include "SPHINX_DevPlayerController.h"
#include "RuleDialogueBox.h"

TWeakObjectPtr<APuzzleManager> APuzzleManager::Instance;

APuzzleManager::APuzzleManager()
{
    PrimaryActorTick.bCanEverTick = true;
    
    
}

void APuzzleManager::BeginPlay()
{
    Super::BeginPlay();



    GetWorld()->GetTimerManager().SetTimerForNextTick([this]() {
        bIsLevelLoaded = true;
        UE_LOG(LogTemp, Log, TEXT("Level loaded. Tick logic enabled."));
    });

    GetWorld()->GetTimerManager().SetTimerForNextTick([this]()
{
    GetWorld()->GetTimerManager().SetTimer(
        InitHandle,
        this,
        &APuzzleManager::EnableGeneration,
        0.5f,   //Delay to wait for world initialization
        false
    );
});



    Instance = this;

    PuzzlesGeneratedStrings.Empty();
    ItemAssets = LoadItemBPs();
    RuleAssets = LoadRuleBPs();
    PPAssets = LoadPuzzlePointBPs();
    PropAssets = LoadPropBPs();
    
    //ActivateMaxPuzzlePoints();
    ActivateProperties();

    PlayerController = ReturnPC();

    if (Everything != nullptr)
    {
        Everything->SetActorHiddenInGame(false);
        Everything->SetActorEnableCollision(true);
        Everything->SetActorTickEnabled(true);
        //UE_LOG(LogTemp, Display, TEXT("Everything set to Active"));
    }
    
    if (Player != nullptr)
    {
        Player->SetActorHiddenInGame(false);
        Player->SetActorEnableCollision(true);
        Player->SetActorTickEnabled(true);
        //UE_LOG(LogTemp, Display, TEXT("Player set to Active"));
    }
    
    if (Generator != nullptr)
    {
        Generator->SetActorHiddenInGame(false);
        Generator->SetActorEnableCollision(true);
        Generator->SetActorTickEnabled(true);
        //UE_LOG(LogTemp, Display, TEXT("Generator set to Active"));

    }

    if (InventoryManager != nullptr)
    {
        InventoryManager->SetActorHiddenInGame(false);
        InventoryManager->SetActorEnableCollision(true);
        InventoryManager->SetActorTickEnabled(true);
        //UE_LOG(LogTemp, Display, TEXT("Generator set to Active"));

    }
    
    if (StartingInventory != nullptr)
    {
        StartingInventory->SetActorHiddenInGame(false);
        StartingInventory->SetActorEnableCollision(true);
        StartingInventory->SetActorTickEnabled(true);
        //UE_LOG(LogTemp, Display, TEXT("Starting Inventory set to Active"));
    }
   
    AssignPlayer();
    UE_LOG(LogTemp, Warning, TEXT("ItemAssets has %d items on BeginPlay"), ItemAssets.Num());
    InitialisePPPtrs();
    PopulateRulePointers();
    SetupDbItemsOnStart();

    if (Debug)
    {
        Generator->CalculateMaxPuzzles();
    }
    DeadProp = NewObject<UItemProperty>(this, UItemProperty::StaticClass());
    InfoProp = NewObject<UItemProperty>(this, UItemProperty::StaticClass());
    if (DeadProp)
    {
        DeadProp->Name = "is";
        DeadProp->Value = "Dead";
    }

    if (InfoProp)
    {
        InfoProp->Name = "is";
        InfoProp->Value = "Info";
    }
}

void APuzzleManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsLevelLoaded|| !bReadyToGenerate) {
        return;
    }
    if (Debug == true)
    {
        return;
    }
    ActivateMaxPuzzlePoints();
    if (ActivePuzzlePoints.Num() > 0 && ActiveGeneratedPuzzles < MaxActivePuzzles && CompletedPuzzles < MaxPuzzles)
    {
        GenerateForActivePuzzlePoints();
    }
}

void APuzzleManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);

    if (Instance.Get() == this)
    {
        Instance = nullptr;
    }

    GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
}

void APuzzleManager::EnableGeneration()
{
    bReadyToGenerate = true;
    UE_LOG(LogTemp, Warning, TEXT("PuzzleManager ready to generate"));
}

void APuzzleManager::ReturnLeaves()
{
    UE_LOG(LogTemp, Display, TEXT("Leaves is %d"), Leaves.Num());
}

void APuzzleManager::AssignPlayer()
{
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Player"), FoundActors);
    if (FoundActors.Num() > 0)
    {
        AActor* FoundActor = FoundActors[0];
        AAvatar* Avatar = Cast<AAvatar>(FoundActor);
        if (Avatar)
        {
            Player = Avatar;
        }
    }
}

void APuzzleManager::ActivateMaxPuzzlePoints()
{
    if (CompletedPuzzles >= MaxPuzzles)
    {
        return;
    }
    
    int SafetyCounter = 0;
    while (ActivePPs < MaxActivePuzzles)
    {
        TArray<AGamePuzzlePoint*> PPsInWorld = GetPPsInWorld();
        for (AGamePuzzlePoint* GPP : PPsInWorld)
        {
            if (!GPP->IsActive)
            {
                UE_LOG(LogTemp, Warning, TEXT("PP %s is in world and is not active"), *GPP->Name);
            }
        }
        int32 RandomInt = FMath::RandRange(0, PPsInWorld.Num() - 1);
        AGamePuzzlePoint* RandPP = PPsInWorld[RandomInt];
        RandPP->PuzzlePointPtr = RandPP->PPToPtr();
        if (RandPP->PuzzlePointPtr)
        {
            UE_LOG(LogTemp, Error, TEXT("PuzzlePointPtr is valid for %s and %s"), *RandPP->Name, *RandPP->PuzzlePointPtr->Name);
        }
        if (RandPP != nullptr && !RandPP->IsActive && !RandPP->InitSpawned && RandPP->PuzzlePointPtr)
        {
            UE_LOG(LogTemp, Warning, TEXT("Attempting to activate puzzle point: %s"), *RandPP->Name);
            ActivatePuzzlePoint(RandPP);
            UE_LOG(LogTemp, Warning, TEXT("Successfully activated puzzle point: %s"), *RandPP->Name);   
            ActivePuzzlePoints.Add(RandPP);
            AccessiblePPs.Add(RandPP->PuzzlePointPtr);
            ++ActivePPs;
            UE_LOG(LogTemp, Error, TEXT("MAX PUZZLEPOINTS ACTIVATED"));
        }
        SafetyCounter++;
        if (SafetyCounter > MaxActivePuzzles)
        {
            UE_LOG(LogTemp, Display, TEXT("Safety Counter for PuzzlePoint Activation triggered"));
            RandPP = nullptr;
            PPsInWorld.Empty();
            break;
        }
    }
}

void APuzzleManager::DeactivatePuzzlePoint(AGamePuzzlePoint* PP)
{
    if (PP != nullptr)
    {
        PP->IsActive = false;
        PP->DespawnInit();
        PP->InitSpawned = false;
        PP->HasPuzzle = false;
        --ActivePPs;
        ActivePuzzlePoints.Remove(PP);
        AccessiblePPs.Remove(PP->PuzzlePointPtr);
        PP->PuzzlePointPtr->GoalDialogue.Empty();
        UE_LOG(LogTemp, Display, TEXT("PuzzlePoint deactivated"));
        //may need to remove rule and pp from tmap
    }
    
}

APuzzleManager* APuzzleManager::GetInstance()
{
    if (!Instance.IsValid())
    {
        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (UWorld* World = Context.World())
            {
                for (TActorIterator<APuzzleManager> It(World); It; ++It)
                {
                    Instance = *It;
                    break;
                }
            }
        }

        if (!Instance.IsValid())
        {
            UE_LOG(LogTemp, Error, TEXT("PuzzleManager instance not found."));
        }
    }

    return Instance.Get();
}

void APuzzleManager::GenerateForActivePuzzlePoints()
{
    //need to delay this
    int SafetyCounter = 0;

    while (ActiveGeneratedPuzzles < MaxActivePuzzles)
    {
        UE_LOG(LogTemp, Error, TEXT("ATTEMPTING TO GENERATE PUZZLES, PuzzlePointPtrs has %d ptrs"), PuzzlePointPtrs.Num());

        for (UPuzzlePoint* PP : PuzzlePointPtrs)
        {
            //UE_LOG(LogTemp, Error, TEXT("CHECKING IF PP IS NOT NULL"));
            AGamePuzzlePoint* OwningGPP = nullptr;
            for (TActorIterator<AGamePuzzlePoint> It(PP->GetWorld()); It; ++It)
            {
                UE_LOG(LogTemp, Display, TEXT("Iterating through GamePuzzlePoints"));
                AGamePuzzlePoint* GPP = *It;
                UE_LOG(LogTemp, Display, TEXT("PP name: %s, GPP name: %s"), *PP->Name, *GPP->Name);
                if (GPP && GPP->Name == PP->Name)  
                {
                    UE_LOG(LogTemp, Display, TEXT("GPP %s == PP %s"), *GPP->Name, *PP->Name);
                    GPP->PuzzlePointPtr = nullptr;
                    GPP->PuzzlePointPtr = PP;
                    OwningGPP = GPP;
                    //UE_LOG(LogTemp, Display, TEXT("OwningGPP = GPP"));
                    break;
                }
            }       
       

            if (PP && OwningGPP && OwningGPP->IsActive && AccessiblePPs[0] && !OwningGPP->HasPuzzle) //need to add && OwningGPP->IsActive !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
            {
                URule* Root = Generator->GeneratePuzzleStartingFrom(PP, AccessiblePPs, 0);
                if (Root)
                {
                    //UE_LOG(LogTemp, Error, TEXT("Root is VALID"));
                    UE_LOG(LogTemp, Error, TEXT("ROOT is %s"), *Root->Action);	
                    UE_LOG(LogTemp, Display, TEXT("PP is %s"), *PP->Name);
                    FRulesStruct NewRules;
                    Leaves.Add(PP, NewRules);
                    //PuzzleRules.Add(PP, NewRules);
                    FindLeaves(Root, PP);
                    UE_LOG(LogTemp, Error, TEXT("RULES ADDED"));

                    FRulesStruct* LeavesRulesStruct = Leaves.Find(PP);
                    if (LeavesRulesStruct != nullptr && LeavesRulesStruct->RulesArray.Num() > 0)
                    {
                        for (URule* Rule : LeavesRulesStruct->RulesArray)
                        {
                            if (Rule)
                            {
                                //Rule->ToInputsPtr();
	                            //Rule->ToOutputsPtr();
	                            //Rule->GetDbItems();
                                RulePPs.Add(Rule->ToPMString(), PP);
                                Rule->OwningPP = PP;
                                UE_LOG(LogTemp, Error, TEXT("RULE %s ASSIGNED TO PP %s"), *Rule->Action, *PP->Name);
                                UE_LOG(LogTemp, Error, TEXT("Leaves size is %d"), Leaves.Num());
                            }
                        }
                    }
            

                    /* FRulesStruct* PuzzleRulesStruct = PuzzleRules.Find(PP);
                    if (PuzzleRulesStruct != nullptr)
                    {
                        for (URule* Rule : PuzzleRulesStruct->RulesArray)
                        {
                            if (Rule)
                            {
                                //Rule->ToInputsPtr();
	                            //Rule->ToOutputsPtr();
	                            //Rule->GetDbItems();
                                RulePPs.Add(Rule->ToPMString(), PP);
                                Rule->OwningPP = PP;
                            }
                        }
                    } */

                   
                    OwningGPP->HasPuzzle = true; 
                    if (OwningGPP->InitNPC != nullptr)
                    {
                        OwningGPP->InitNPC->OwningPP = PP;
                        UE_LOG(LogTemp, Error, TEXT("OwningGPP has set OwningPP for InitNPC"));
                        OwningGPP->InitialiseInitNPC();
                    }
                    else
                    {
                        UE_LOG(LogTemp, Display, TEXT("PM: OwningGPP->InitNPC is not valid"));
                    }

                    if (PuzzleTracker)
                    {
                        UE_LOG(LogTemp, Display, TEXT("TEST123: PuzzleTracker is valid in PM"));
                    }
                    else
                    {
                        UE_LOG(LogTemp, Display, TEXT("TEST123: PuzzleTracker is null in PM"));
                    }

                    ++ActiveGeneratedPuzzles;
                    if (ActiveGeneratedPuzzles >= MaxActivePuzzles)
                    {
                        return;
                    }
                }
                else 
                {
                    UE_LOG(LogTemp, Error, TEXT("Root is null"));
                }
            
            
            }
            
        }
        SafetyCounter++;
        if (SafetyCounter > 1)
        {
            UE_LOG(LogTemp, Display, TEXT("Safety Counter triggered, there are %d active puzzle points in ActivePPs but there are %d in ActivePuzzlePoints"), ActivePPs, ActivePuzzlePoints.Num());
            for (AGamePuzzlePoint* GPP : ActivePuzzlePoints)
            {
                UE_LOG(LogTemp, Display, TEXT("PP %s is Active"), *GPP->Name);
            }
            break;
        }
    }
}

TArray<URule*> APuzzleManager::RulesFor(UGameItem* GameItem) //returns rules from generated puzzles
{
    TArray<URule*> Rules;
    TArray<URule*> DbRules;
    UE_LOG(LogTemp, Warning, TEXT("Total Puzzle Points in Leaves: %d"), Leaves.Num());

    if (Leaves.Num() == 0) 
    {
        UE_LOG(LogTemp, Error, TEXT("Leaves map is empty."));
        return Rules;
    }

    /* for (TPair<UPuzzlePoint*, FRulesStruct>& Pair : Leaves)
    {
        FRulesStruct* FoundLeavesRules = &Pair.Value;
        UE_LOG(LogTemp, Warning, TEXT("RulesArray size for PP %p is %d"), Pair.Key, FoundLeavesRules->RulesArray.Num());
        UPuzzlePoint* PP = Pair.Key;
        if (PP)
        {
            UE_LOG(LogTemp, Warning, TEXT("PP in RulesFor is valid"));
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("PP in RulesFor is null"));
            continue;
        } */

    if (SPHINX3Mode || BadPuzzlesMode) //returns every rule in rulespointers if in SPHINX3Mode
    {
        if (RulePointers.Num() > 0)
        {
            for (URule* Rule : RulePointers)
            {
                if (IsValid(Rule) && Rule && Rule->Inputs.Num() > 0)
                {
                    //UE_LOG(LogTemp, Warning, TEXT("SPHINX3: Rule %s passed to AddApplicableRule from RulesFor"), *Rule->Action);
                    AddApplicableRule(Rule, GameItem, Rules);
                    Rules.Add(Rule);
                }
                else
                {
                    //UE_LOG(LogTemp, Display, TEXT("SPHINX3: Rule in RulesPointers is not valid"));
                }  
            }
            
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("SPHINX3: RulePointers is empty"));
        }
    }

    else //returns rules only for active puzzles if not in SPHINX3Mode
    {
        for (TPair<UPuzzlePoint*, FRulesStruct>& Pair : Leaves)
        {
            FRulesStruct* FoundLeavesRules = &Pair.Value;
            //UE_LOG(LogTemp, Warning, TEXT("RulesArray size for PP %p is %d"), Pair.Key, FoundLeavesRules->RulesArray.Num());
            UPuzzlePoint* PP = Pair.Key;
            if (PP)
            {
                //UE_LOG(LogTemp, Warning, TEXT("PP in RulesFor is valid"));
            }
            else
            {
                //UE_LOG(LogTemp, Warning, TEXT("PP in RulesFor is null"));
                continue;
            }


        
            if (FoundLeavesRules)
            {
                if (FoundLeavesRules->RulesArray.Num() > 0)
                {
                    for (URule* Rule: FoundLeavesRules->RulesArray) 
                    {
                        if (IsValid(Rule) && Rule && Rule->Inputs.Num() > 0)
                        {
                            //UE_LOG(LogTemp, Warning, TEXT("Rule %s passed to AddApplicableRule from RulesFor"), *Rule->Action);
                            AddApplicableRule(Rule, GameItem, Rules);
                            Rules.Add(Rule);
                            //GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("Rule added from RulesFor: %s"), *Rule->Action));
                        }    
                        else
                        {
                            UE_LOG(LogTemp, Warning, TEXT("RulesFor called but no rules found"));
                        } 
                    }
                }
                else
                {
                    UE_LOG(LogTemp, Display, TEXT("FoundLeavesRules->RulesArray.Num() is 0"));
                }
            
                //UE_LOG(LogTemp, Warning, TEXT("FoundLeavesRules in RulesFor is valid and is %s"), *FoundLeavesRules->RulesArray[1]->Action);
           
            }    
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("FoundLeavesRules in RulesFor is null"));
                //RulesFor(GameItem);
                continue;
            }
        
        }
    }
    
    
    /* if (GameItem && GameItem->DbItem)
    {
        DbRules = GetRulesWithInput(GameItem->DbItem);
    }
     
    if (DbRules.Num() == 0)
    {
        UE_LOG(LogTemp, Display, TEXT("DbRules in RulesFor is 0"));
        return DbRules;
    }

    for (int i  = DbRules.Num() - 1; i >= 0; i--)
    {
        if (DbRules.IsValidIndex(i) && DbRules[i]->Inputs.Num() > 0)
        {
            UE_LOG(LogTemp, Warning, TEXT("DbRules[%d]->Inputs[0] is %s, GameItem is %s"), i, *DbRules[i]->Inputs[0]->Name, *GameItem->Name);
            DbRules[i]->Inputs[0]->GameItem = GameItem; //Incorrect GameItem is being set here
            if (FindItemsForOutputs(DbRules[i]) && !Rules.Contains(DbRules[i]))
            {
                UE_LOG(LogTemp, Display, TEXT("%s added to Rules in RulesFor"), *DbRules[i]->ToString());
                Rules.Add(DbRules[i]);
            }
        }
    }   */
    if (Rules.Num() > 0)
    {
        UE_LOG(LogTemp, Display, TEXT("Returning Rules with %s"), *Rules[0]->Action);
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("No rules found for the given GameItem"));
    }
    
    return Rules;
}

/* UItem* APuzzleManager::GetObject(FString ItemName)
{
    //UE_LOG(LogTemp, Display, TEXT("Searching for DbItem with name: %s"), *ItemName);
    for (TSubclassOf<UItem> ItemClass : ItemAssets)
    {
        UItem* NewItem = NewObject<UItem>(this, ItemClass);
        if (NewItem && NewItem->Name == ItemName)
        {
            UE_LOG(LogTemp, Error, TEXT("NewItem that has been created has the name: %s"), *NewItem->Name);
            return NewItem;
        }

    }

    UE_LOG(LogTemp, Error, TEXT("GetObject called with Name: %s. No Item found."), *ItemName);
    return nullptr; 
} */

UItem* APuzzleManager::GetObject(FString ItemName)
{
    for (UItem* Item : AllItems)
    {
        if (Item && Item->Name == ItemName)
        {
            UE_LOG(LogTemp, Warning, TEXT("GETOBJECT: FOUND %s"), *Item->Name);
            return Item;
        }
    }
    UE_LOG(LogTemp, Error, TEXT("GetObject called with Name: %s. No Item found."), *ItemName);
    return nullptr;
}

void APuzzleManager::AddApplicableRule(URule* Rule, UGameItem* GameItem, TArray<URule*> Rules)
{
    //UE_LOG(LogTemp, Display, TEXT("AddApplicableRule: %s is Rule. %s is GameItem. Rule has %d inputs"), *Rule->ToString(), *GameItem->Name, Rule->Inputs.Num());
    if (Rule && Rule->Inputs.Num() > 0 && Rule->Inputs[0] != nullptr)
    {
        //UE_LOG(LogTemp, Display, TEXT("Rule->Inputs[0] is %s and GameItem is %s"), *Rule->Inputs[0]->Name, *GameItem->Name);
        if (Rule->Inputs[0]->Name == GameItem->Name)
        {
            if (!Rules.Contains(Rule))
            {
                //UE_LOG(LogTemp, Display, TEXT("Found: %s %s"), *GameItem->Name, *Rule->Action);
                Rule->Inputs[0]->GameItem = GameItem;
                //UE_LOG(LogTemp, Error, TEXT("GameItem is %s"), *GameItem->Name);

                Rules.Add(Rule);
                //UE_LOG(LogTemp, Display, TEXT("Rule %s should be added to Rules in AddApplicableRule, Rules has %d rules in it"), *Rule->ToString(), Rules.Num());
            }
            else
            {
                UE_LOG(LogTemp, Display, TEXT("Input[0] in AddApplicableRule !Contain Rule"));
            }
        }
        else
        {
            //UE_LOG(LogTemp, Display, TEXT("Rule->Inputs[0] %s does not equal GameItem %s"), *Rule->Inputs[0]->Name, *GameItem->Name);
            //UE_LOG(LogTemp, Display, TEXT("Rules in AddApplicableRule has %d rules"), Rules.Num());
        }
    }
    else if (Rule->Inputs[1] && Rule->Inputs[1]->Name == GameItem->Name)
    {
        //UE_LOG(LogTemp, Display, TEXT("Rule->Inputs[1] is %s and GameItem is %s"), *Rule->Inputs[1]->Name, *GameItem->Name);
        if (!Rules.Contains(Rule))
        {
            //UE_LOG(LogTemp, Display, TEXT("Found: %s %s"), *GameItem->Name, *Rule->Action);
            Rule->Inputs[1]->GameItem = GameItem;
            //UE_LOG(LogTemp, Error, TEXT("GameItem is %s"), *GameItem->Name);

            Rules.Add(Rule);
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("Input[1] in AddApplicableRule !Contain Rule"));
        }
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("Inputs in AddApplicableRule are null"));
    }
}

void APuzzleManager::ExecuteRule(URule* Rule, const TArray<UGameItem*> ItemsToDestroy) //needs to be updated to accomodate removal of interaction gating 
{
    UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: PMInstance->ExecuteRule called"));
    UWorld* World = GetWorld();
    UPuzzlePoint* FoundPP = nullptr;
    UPuzzlePoint** FoundPuzzlePoint = RulePPs.Find(Rule->ToPMString()); 

    if (!Rule->RuleDialogue.IsEmpty())
    {
        PlayerController->RuleDialogueBox = CreateWidget<URuleDialogueBox>(PlayerController, PlayerController->RuleDialogueBoxClass);
        if (IsValid(PlayerController->RuleDialogueBox) && IsValid(PlayerController->RuleDialogueBox->DialogueText))
        {
            FString LocalText = Rule->RuleDialogue;
            PlayerController->RuleDialogueBox->AddToViewport(100);
            PlayerController->RuleDialogueBox->SetVisibility(ESlateVisibility::Visible);

            if (IsValid(PlayerController->RuleDialogueBox))
            {
                PlayerController->RuleDialogueBox->ChangeText(PlayerController->RuleDialogueBox->DialogueText, LocalText);
            }

            GetWorld()->GetTimerManager().SetTimerForNextTick([this]() 
            {
                FInputModeUIOnly InputMode;
                InputMode.SetWidgetToFocus(PlayerController->RuleDialogueBox->TakeWidget()); 
                InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
                PlayerController->SetInputMode(InputMode);
                PlayerController->bShowMouseCursor = true;
                PlayerController->RuleDialogueBox->SetKeyboardFocus();
    
            });
            
        }
    }
    else UE_LOG(LogTemp, Display, TEXT("RuleDialogue is empty"));

    if (FoundPuzzlePoint)
    {
        FoundPP = *FoundPuzzlePoint;
    }
    else
    {
        FoundPP = nullptr;
        if (PlayerController && PlayerController->ActionMenu)
        {
            PlayerController->OnExitButtonClicked();
        }
        UE_LOG(LogTemp, Display, TEXT("SPHINX3: ExecuteRule called on rule that's not part of a puzzle"));
    }

    if (FoundPP) //ie. if the executed rule was part of an active puzzle
    {
        AGamePuzzlePoint* OwningGPP = nullptr;
        UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: FoundPP %s is valid for Rule %s"), *FoundPP->Name, *Rule->Action);
        for (TActorIterator<AGamePuzzlePoint> It(World); It; ++It)
        {
            AGamePuzzlePoint* GPP = *It;
            if (GPP && FoundPP)
            {
                if (GPP && GPP->Name == FoundPP->Name)  
                {
                    OwningGPP = GPP;
                    UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: OwningGPP = GPP"));
                    break;
                }
            }
        
        } 
    
        FRulesStruct* FoundLeavesRules = Leaves.Find(FoundPP);
        if (FoundLeavesRules)
        {
            //UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Main Rule is %s"), *Rule->Action);
            for (URule* FRule : FoundLeavesRules->RulesArray)
            {
                //UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: Rule %s is in RulesArray"), *FRule->Action);
            }
        }
        else
        {
            return;
        }
        
        FString FoundRuleOneString;

        if (FoundLeavesRules->RulesArray.IsValidIndex(1))
        {
            URule* FoundRuleOne = FoundLeavesRules->RulesArray[1]; //gets final rule in puzzle, the rule needed to get the goal. The [0] rule is always empty, [1] is the first actual rule. 
            FoundRuleOneString = FoundRuleOne ? FoundRuleOne->ToPMString() : TEXT("");
        }
        
        FString RuleString = Rule->ToPMString();

        UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: RULESTRING is %s"), *RuleString);

        TArray<URule*> PendingRemovals;

        for (URule* SRule : FoundLeavesRules->RulesArray)
        {
            if (SRule)
            {
                UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: %s has %d inputs and %d outputs"), *SRule->ToPMString(), SRule->Inputs.Num(), SRule->Outputs.Num());
                if (RuleString == SRule->ToPMString())
                {
                    Rule = SRule;
                    TArray<URule*> RulesToRemove;
                    for (URule* ARule : FoundLeavesRules->RulesArray)
                    {
                        if (Rule->ToPMString() == ARule->ToPMString())
                        {
                            RulesToRemove.Add(ARule);
                        } 
                    }

                    for (URule* BRule : RulesToRemove)
                    {
                        if (BRule)
                        {
                            PendingRemovals.Add(BRule);
                        }
                    }
                    //230425 addition
                    //If the rule needed to reach the goal is the same as the rule that has just been executed then the puzzle is complete
                    //OR if there is only the blank rule [0] left in the array, then the puzzle is also complete. 
                    if (FoundRuleOneString == RuleString /* || FoundLeavesRules->RulesArray.Num() == 1 */)
                    {
                        UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Puzzle for PP: %s completed!"), *FoundPP->Name);
                        ++CompletedPuzzles;
                        if (PuzzleTracker)
                        {
                            PuzzleTracker->UpdateText(CompletedPuzzles); //need to expose to BPs
                        }
                        if (SolvedSoundCue)
                        {
                            UE_LOG(LogTemp, Display, TEXT("Playing completion sound"));
                            FVector Location = FVector(0.0f, 0.0f, 0.0f);
                            UGameplayStatics::PlaySoundAtLocation(this, SolvedSoundCue, Location);
                        }
                        if (PlayerController)
                        {
                            if (Player->IsHoldingItem)
                            {
                                if (Player->HeldGameItem)
                                {
                                    PlayerController->DropGameItem(Player->HeldGameItem);
                                }
                                if (PlayerController->ActionMenu)
                                {
                                    PlayerController->OnExitButtonClicked();
                                }
                            }
                            else
                            {
                                PlayerController->OnExitButtonClicked();
                            }
                        }       
                        if (OwningGPP) //implement thanks dialogue and NPC despawning here
                        {
                            GPPToFind = OwningGPP;
                            RuleToFind = Rule;
                            
                            if (PlayerController->RuleDialogueBox)
                            {
                                PlayerController->RuleDialogueBox->RemoveFromParent();
                                PlayerController->RuleDialogueBox = nullptr;
                            }

                            PlayerController->RuleDialogueBox = CreateWidget<URuleDialogueBox>(PlayerController, PlayerController->RuleDialogueBoxClass);
                            if (IsValid(PlayerController->RuleDialogueBox) && IsValid(PlayerController->RuleDialogueBox->DialogueText))
                            {
                                FString LocalText = OwningGPP->PuzzlePointPtr->MainGoal->ThanksDialogue;
                                PlayerController->RuleDialogueBox->AddToViewport(10);
                                PlayerController->RuleDialogueBox->SetVisibility(ESlateVisibility::Visible);

                                if (IsValid(PlayerController->RuleDialogueBox))
                                {
                                    PlayerController->RuleDialogueBox->ChangeText(PlayerController->RuleDialogueBox->DialogueText, LocalText);
                                }
                            
                                GetWorld()->GetTimerManager().SetTimerForNextTick([this]() 
                                {
                                    FInputModeUIOnly InputMode;
                                    InputMode.SetWidgetToFocus(PlayerController->RuleDialogueBox->TakeWidget()); 
                                    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
                                    PlayerController->SetInputMode(InputMode);
                                    PlayerController->bShowMouseCursor = true;
                                    PlayerController->RuleDialogueBox->SetKeyboardFocus();
    
                                });
                                OwningGPP->InitNPC->OwningPP->GoalDialogue = OwningGPP->PuzzlePointPtr->MainGoal->ThanksDialogue; //remove if necessary, may not work
                                UE_LOG(LogTemp, Display, TEXT("After puzzle completed: OwningGPP->PuzzlePointPtr->MainGoal->ThanksDialogue"));
                                //FTimerDelegate TimerDel;
			                    //TimerDel.BindUFunction(this, FName("DestroyDialogue"), PlayerController->DialogueBox);
			                    //FTimerHandle TimerHandle;
			                    //GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDel, 5.0f, false);
                            }   
                            else
                            {
                                UE_LOG(LogTemp, Display, TEXT("Dialogue widget is null"));
                            }

                            if (!IsGPPInViewport())
                            {
                                UE_LOG(LogTemp, Display, TEXT("GPP is not in viewport, OwningGPP is valid"));
                                DeactivatePuzzlePoint(OwningGPP);
                                RulePPs.Remove(Rule->ToPMString());
                                --ActiveGeneratedPuzzles;
                                GPPToFind = nullptr;
                                RuleToFind = nullptr;
                                UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: ActiveGeneratedPuzzles is %d"), ActiveGeneratedPuzzles);
                            }
                            else
                            {
                                UE_LOG(LogTemp, Display, TEXT("GPP is in viewport"));
                                FTimerDelegate TimerDel;
			                    TimerDel.BindUFunction(this, FName("RetryIsGPPInViewPort"), OwningGPP);
			                    FTimerHandle TimerHandle;
			                    GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDel, 5.0f, false);
                            }
                        }
                        break;
                    }
                    else
                    {
                        if (SolvedSoundCue)
                        {
                            FVector Location = FVector(0.0f, 0.0f, 0.0f);
                            UGameplayStatics::PlaySoundAtLocation(this, SolvedSoundCue, Location);
                        }
                        if (PlayerController)
                        {
                            if (Player->IsHoldingItem)
                            {
                                if (Player->HeldGameItem)
                                {
                                    PlayerController->DropGameItem(Player->HeldGameItem);
                                }
                                if (PlayerController->ActionMenu)
                                {
                                    PlayerController->OnExitButtonClicked();
                                }
                            }
                            else
                            {
                                PlayerController->OnExitButtonClicked();
                            }
                        }
                        UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: PUZZLE STILL HAS RULES LEFT!!!"));
                        
                    }
                }
            }       
        }

        for (URule* RuleToRemove : PendingRemovals)
        {
            FoundLeavesRules->RulesArray.Remove(RuleToRemove);
        }
    } 

    UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: ItemsToDestroy has %d items"), ItemsToDestroy.Num());
	for (UGameItem* GI : ItemsToDestroy)
	{
		UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: %s is in ItemsToDestroy"), *GI->Name);
		if (SPHINX3Mode && RespawnItem(GI, Rule))
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Item %s marked for respawn"), *GI->Name);
			AGenerator* Gen = AGenerator::GetInstance();
			UPuzzlePoint* NewPP = nullptr;
			URule* NewRule = nullptr;
			Gen->Spawn(World, GI->DbItem, NewRule, NewPP, true);
		}
        else if (BadPuzzlesMode && RespawnItem(GI, Rule))
        {
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Item %s marked for respawn"), *GI->Name);
			AGenerator* Gen = AGenerator::GetInstance();
			UPuzzlePoint* NewPP = nullptr;
			URule* NewRule = nullptr;
			Gen->Spawn(World, GI->DbItem, NewRule, NewPP, true);
		}
	}
/*     if (PlayerController)
    {
        if (PlayerController->ActionMenu)
        {
            PlayerController->ActionMenu->RemoveFromParent();
        }
    }
 */
}

bool APuzzleManager::RespawnItem(UGameItem* GameItem, URule* Rule)
{
	UE_LOG(LogTemp, Display, TEXT("RESPAWNITEM: Called for %s"), *GameItem->Name);
	TArray<URule*> ActiveRules;
	bool ToBeRespawned = false;
	for (TPair<UPuzzlePoint*, FRulesStruct>& Pair : Leaves)
	{
		FRulesStruct* FoundLeavesRules = &Pair.Value;
        UPuzzlePoint* PP = Pair.Key;
        if (FoundLeavesRules)
        {
            if (FoundLeavesRules->RulesArray.Num() > 0)
            {
                for (URule* NewRule: FoundLeavesRules->RulesArray) 
                {
                    if (IsValid(NewRule) && NewRule && NewRule->Inputs.Num() > 0)
                    {
                        ActiveRules.Add(NewRule);
                    }    
                }
            } 
        }
	}

	//add if it's an output of an active rule then it is not respawned
	if (Rule)
	{
		if (ActiveRules.Contains(Rule))
		{
			UE_LOG(LogTemp, Display, TEXT("RESPAWNITEM: REMOVING RULE"));
			ActiveRules.Remove(Rule);
		}
	}

	UE_LOG(LogTemp, Display, TEXT("RESPAWNITEM: ActiveRules has %d rules"), ActiveRules.Num());
	bool IsInput = false;
	bool IsOutput = false;
	for (URule* AR : ActiveRules)
	{
		if (AR)
		{
			if (AR->ContainsInputRespawn(GameItem))
			{
				IsInput = true;
				break;
			} 
		}
	}
	for (URule* AR : ActiveRules)
	{
		if (AR->ContainsOutputRespawn(GameItem))
		{
			IsOutput = true;
			break;
		}
	}
	
	if (IsInput && !IsOutput)
	{
		ToBeRespawned = true;
	}

	return ToBeRespawned;
	//get active puzzle rules, new PM function
	//if (!ActiveRules.Contains(Rule))
	//check if input is part of any active rules inputs or outputs
	//if yes, check if at least one of item is in world
	//if no, spawn item
}

void APuzzleManager::DestroyDialogue()
{
    if (PlayerController->DialogueBox)
    {
        PlayerController->DialogueBox->RemoveFromParent();
        PlayerController->DialogueBox = nullptr;
    }
}

void APuzzleManager::FindLeaves(URule* Parent, UPuzzlePoint* PP)
{
    if (Parent->Children.Num() == 0)
    {
        UE_LOG(LogTemp, Error, TEXT("Rule %s has no children"), *Parent->ToString());
        Leaves.FindOrAdd(PP).RulesArray.Add(Parent);
        UE_LOG(LogTemp, Display, TEXT("Rule added to RulesArray %s"), *Parent->Action);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Rule %s has %d children"), *Parent->ToString(), Parent->Children.Num());
        for (URule* Child : Parent->Children)
        {
            if (Child)
            {
                UE_LOG(LogTemp, Display, TEXT("%s is a child of %s"), *Child->ToString(), *Parent->ToString());
            }
        }
        FRulesStruct* FoundRulesStruct = Leaves.Find(PP);
        if (FoundRulesStruct && !FoundRulesStruct->RulesArray.Contains(Parent))
        {
            FoundRulesStruct->RulesArray.Add(Parent);
            UE_LOG(LogTemp, Display, TEXT("Rule added to RulesArray %s"), *Parent->Action);
        }
        for (URule* Child : Parent->Children)
        {
            if (Child != nullptr)
            {
                FindLeaves(Child, PP);
            }
        }
    }
}

bool APuzzleManager::FindItemsForOutputs(URule* Rule)
{
    for (UTerm* Output : Rule->Outputs)
    {
        bool Found = false;
        for (UTerm* Input : Rule->Inputs)
        {
            if (Input != nullptr && Output->Name == Input->Name)
            {
                Found = true;
            }
        }
        if (!Found)
        {
            TArray<UPuzzlePoint*> PPArray;
            TArray<UItem*> ItemArray;
            TArray<UItem*> PossibleItems = FindDbItemsFor(Output, PPArray, ItemArray);
            if (PossibleItems.Num() > 0)
            {
                int32 RandomIndex = FMath::RandRange(0, PossibleItems.Num() - 1);
                Output->DbItem = PossibleItems[RandomIndex];
            }
            else
            {
                return false;
            }
        }
    }
    return true;
}

void APuzzleManager::AddPuzzle(UPuzzlePoint* PP, FString Puzzle, FString GoalString)
{
    PuzzlesGenerated.Add(PP, Puzzle);
    PuzzlesGeneratedStrings.Add(Puzzle);
    
    if (PP->MainGoal)
    {
        PickedGoalStrings.Add(GoalString);
        GoalsPicked.Add(PP->MainGoal);
        UE_LOG(LogTemp, Display, TEXT("GOAL ADDED TO PICKED GOALS"));
    }
    
    UE_LOG(LogTemp, Error, TEXT("Puzzle added to PuzzlesGenerated: %s"), *Puzzle);

    for (int32 i = 0; i < Generator->SpawnedItems.Num() - 1; i++)
    {
        UE_LOG(LogTemp, Display, TEXT("Generator->SpawnedItems: %s"), *Generator->SpawnedItems[i]);
    }
}

bool APuzzleManager::HasItemOfType(UTerm* Term, TArray<UPuzzlePoint*> NewAccessiblePPs, TArray<UItem*> ItemsInLevel)
{
    for (TSubclassOf<UItem> DbItem : ItemAssets)
    {
        if (DbItem != nullptr)
        {
            UItem* DbItemPtr = NewObject<UItem>(this, DbItem);
            if (DbItemPtr && (DbItemPtr->Name == Term->Name || DbItemPtr->GetSuperTypes().Contains(Term->Name)) && DbItemPtr->IsAccessible(NewAccessiblePPs, ItemsInLevel))
            {
                return true;
            }
        }
    }
    return false;
}

bool APuzzleManager::HasItemOfTypeDebug(UTerm* Term)
{
    for (TSubclassOf<UItem> DbItem : ItemAssets)
    {
        if (DbItem != nullptr)
        {
            UItem* DbItemPtr = NewObject<UItem>(this, DbItem);
            if (DbItemPtr && (DbItemPtr->Name == Term->Name || DbItemPtr->GetSuperTypes().Contains(Term->Name)))
            {
                return true;
            }
        }
    }
    return false;
}
TArray<UItem*> APuzzleManager::GetItemsOfType(FString ItemName, TArray<UPuzzlePoint*> NewAccessiblePPs, TArray<UItem*> ItemsInLevel)
{
    TArray<UItem*> MatchingItems;
    for (TSubclassOf<UItem> DbItem : ItemAssets)
    {
        if (DbItem != nullptr)
        {
            UItem* DbItemPtr = NewObject<UItem>(this, DbItem);

            if (DbItemPtr && DbItemPtr->Name == ItemName || DbItemPtr->GetSuperTypes().Contains(ItemName))
            {
                MatchingItems.Add(DbItemPtr);
            }
        }
    }
    return MatchingItems;
}

TArray<UItem*> APuzzleManager::FindDbItemsFor(UTerm* Term, TArray<UPuzzlePoint*> NewAccessiblePPs, TArray<UItem*> ItemsInLevel)
{
    //UE_LOG(LogTemp, Warning, TEXT("FindDbItemsFor called and AllItems has %d items"), AllItems.Num());
    //UE_LOG(LogTemp, Display, TEXT("AllItems[0] is %s and has %d properties: %s %s"), *AllItems[0]->Name, AllItems[0]->Properties.Num(), *AllItems[0]->Properties[0]->Name, *AllItems[0]->Properties[0]->Value);
    
    TArray<UItem*> MatchingItems;
    for (UItem* DbItem : AllItems)
    {
        if (DbItem && DbItem->Matches(Term))
        {
            //UE_LOG(LogTemp, Display, TEXT("DbItem: '%s' matches term '%s'"), *DbItem->Name, *Term->Name);
        }
        else
        {
            //UE_LOG(LogTemp, Display, TEXT("DbItem: '%s'  does not match term '%s'"), *DbItem->Name, *Term->Name);
        }
        
        if (DbItem && DbItem->Matches(Term) && DbItem->IsAccessible(AccessiblePPs, ItemsInLevel))
        {
            MatchingItems.Add(DbItem);
            //UE_LOG(LogTemp, Warning, TEXT("DbItem %s is valid and matches so it should work!!!!!!!!!!!!!!!!!!!!!!!!!!!"), *DbItem->Name);
        }
    }
    
    /* TArray<UItem*> NAllItems = GetAllItems();

    for (UItem* DbItem : NAllItems)
    {
        if (DbItem && DbItem->Matches(Term) && DbItem->IsAccessible(AccessiblePPs, ItemsInLevel))
        {
            MatchingItems.Add(DbItem);
            UE_LOG(LogTemp, Warning, TEXT("DbItem %s added to MatchingItems"), *DbItem->Name);
        }
    } */
    return MatchingItems;
}

TArray<UItem*> APuzzleManager::FindDbItemsForDebug(UTerm* Term)
{
    //UE_LOG(LogTemp, Warning, TEXT("FindDbItemsFor called and AllItems has %d items"), AllItems.Num());
    //UE_LOG(LogTemp, Display, TEXT("AllItems[0] is %s and has %d properties: %s %s"), *AllItems[0]->Name, AllItems[0]->Properties.Num(), *AllItems[0]->Properties[0]->Name, *AllItems[0]->Properties[0]->Value);
    
    TArray<UItem*> MatchingItems;
    for (UItem* DbItem : AllItems)
    {
        if (DbItem && DbItem->Matches(Term))
        {
            //UE_LOG(LogTemp, Display, TEXT("DbItem: '%s' matches term '%s'"), *DbItem->Name, *Term->Name);
        }
        else
        {
            //UE_LOG(LogTemp, Display, TEXT("DbItem: '%s'  does not match term '%s'"), *DbItem->Name, *Term->Name);
        }
        
        if (DbItem && DbItem->Matches(Term))
        {
            MatchingItems.Add(DbItem);
            //UE_LOG(LogTemp, Warning, TEXT("DbItem %s is valid and matches so it should work!!!!!!!!!!!!!!!!!!!!!!!!!!!"), *DbItem->Name);
        }
    }
    
    /* TArray<UItem*> NAllItems = GetAllItems();

    for (UItem* DbItem : NAllItems)
    {
        if (DbItem && DbItem->Matches(Term) && DbItem->IsAccessible(AccessiblePPs, ItemsInLevel))
        {
            MatchingItems.Add(DbItem);
            UE_LOG(LogTemp, Warning, TEXT("DbItem %s added to MatchingItems"), *DbItem->Name);
        }
    } */
    return MatchingItems;
}

TArray<URule*> APuzzleManager::GetRulesWithInput(UItem* DbItem)
{
    TArray<URule*> Rules;
    if (!DbItem)
    {
        UE_LOG(LogTemp, Display, TEXT("DbItem in GetRulesWithInput is null"));
        return Rules;
    }
    else
    {
        UE_LOG(LogTemp, Display, TEXT("DbItem in GetRulesWithInput is not null and is %s"), *DbItem->Name);
        DbItem->ToPropPtrs();
    }

    for (URule* RuleToCheck : RulePointers)
    {
        if (RuleToCheck && RuleToCheck->Inputs.Num() > 0 && DbItem)
        {
            for (UTerm* Input : RuleToCheck->Inputs)
            {
                if (Input != nullptr && DbItem != nullptr) 
                {
                    const TArray<FString>& SuperTypes = DbItem->GetSuperTypes();
                    if (Input->Name == DbItem->Name || (SuperTypes.Num() > 0 && SuperTypes.Contains(Input->Name)))
                    {
                        Rules.Add(RuleToCheck);
                        break;
                    }
                }
                else
                {
                    UE_LOG(LogTemp, Display, TEXT("Input in GetRulesWithInput is null"));
                }

                for (UItemProperty* DbItemProp : DbItem->Properties)
                {
                    if (DbItemProp && Input)
                    {
                        UE_LOG(LogTemp, Display, TEXT("DbItem: %s has prop %s %s"), *DbItem->Name, *DbItemProp->Name, *DbItemProp->Value);
                        for (UItemProperty* InputProp : Input->Properties)
                        {
                            if (InputProp)
                            {
                                UE_LOG(LogTemp, Display, TEXT("Input: %s has prop %s %s"), *Input->Name, *InputProp->Name, *InputProp->Value);
                                if (DbItemProp->Name == InputProp->Name && DbItemProp->Value == InputProp->Value)
                                {
                                    UE_LOG(LogTemp, Display, TEXT("Adding rule %s to Rules in GetRulesWithInput"), *RuleToCheck->ToString());
                                    Rules.Add(RuleToCheck);
                                    break;
                                }
                            }
                        }
                    }
                } 
            }
            
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("Something, probs DbItem is wrong"));
        } 
    }
    return Rules;
}

TArray<URule*> APuzzleManager::GetRulesWithOutput(UTerm* Term)
{
    TArray<URule*> Rules;
    UE_LOG(LogTemp, Display, TEXT("GetRulesWithOutput - term: %s"), *Term->GetTermAsString());
    for (int32 i = 0; i < RuleAssets.Num() - 1; i++)
    {
        if (RuleAssets[i] != nullptr)
        {
            URule* RuleToAdd = NewObject<URule>(this, RuleAssets[i]);
            RuleToAdd->ToOutputsPtr();

            if (RuleToAdd && RuleToAdd->Outputs.Num() > 0 && RuleToAdd->Outputs[0]->Name == Term->Name && RuleToAdd->Outputs[0] != nullptr)
            {
                Rules.Add(RuleToAdd);
            }
        }
    }
    return Rules;
}

TArray<UItem*> APuzzleManager::GetAllItems()
{
    TArray<UItem*> Objects;
    for (TSubclassOf<UItem> AssetClass : ItemAssets)
    {
        if (AssetClass != nullptr)
        {
            UItem* NewItem = NewObject<UItem>(this, AssetClass);
            if (NewItem)
            {
                Objects.Add(NewItem);
            }
        }
    }
    return Objects;
}

TArray<URule*> APuzzleManager::GetAllRules()
{
    TArray<URule*> Objects;
    for (TSubclassOf<URule> AssetClass : RuleAssets)
    {
        if (AssetClass != nullptr)
        {
            URule* NewRule = NewObject<URule>(this, AssetClass);
            if (NewRule)
            {
                Objects.Add(NewRule);
            }
        }
    }
    return Objects;
}

TArray<UItemProperty*> APuzzleManager::GetAllProps()
{
    TArray<UItemProperty*> Objects;
    for (TSubclassOf<UItemProperty> AssetClass : PropAssets)
    {
        if (AssetClass != nullptr)
        {
            UItemProperty* NewProp = NewObject<UItemProperty>(this, AssetClass);
            if (NewProp)
            {
                Objects.Add(NewProp);
            }
        }
    }
    return Objects;
}

TArray<UPuzzlePoint*> APuzzleManager::GetAllPPs()
{
    TArray<UPuzzlePoint*> Objects;
    for (TSubclassOf<UPuzzlePoint> AssetClass : PPAssets)
    {
        if (AssetClass != nullptr)
        {
            UPuzzlePoint* NewPP = NewObject<UPuzzlePoint>(this, AssetClass);
            if (NewPP)
            {
                Objects.Add(NewPP);
            }
        }
    }
    return Objects;
}

void APuzzleManager::UpdatePlayerProperties(UItemProperty* Property)
{
    if (GetPlayer()->GetProperty(Property->Name) != nullptr)
    {
        GetPlayer()->GetProperty(Property->Name)->Value = Property->Value;
    }
    else
    {
        GetPlayer()->Properties.Add(Property);
    }
}


UGameItem* APuzzleManager::GetPlayer()
{
    if (Player != nullptr)
    {

        return Player->GameItem;
    }
    return nullptr;
}

bool APuzzleManager::PuzzleContains(UItem* Item, URule* Parent)
{
    if (Parent->ContainsItem(Item))
    {
        return true;
    }
    if (Parent->Children.Num() == 0)
    {
        UE_LOG(LogTemp, Display, TEXT("Rule %s has no children."), *Parent->ToString());
        return false;
    }
    else
    {
        for (URule* Child : Parent->Children)
        {
            if (PuzzleContains(Item, Child))
            {
                return true;
            }
        }
    }
    return false;
}

FString APuzzleManager::GetHint()
{
    if (CurrentArea != nullptr)
    {
        return CurrentArea->GetHint();
    }
    return FString();
}

FString APuzzleManager::GetObjective()
{
    if (CurrentArea != nullptr)
    {
        return CurrentArea->GetObjective();
    }
    return FString();
}

FString APuzzleManager::GetCurrentAreaName()
{
    if (CurrentArea != nullptr)
    {
        return CurrentArea->Name;
    }
    return FString();
}

UArea* APuzzleManager::GetCurrentArea()
{
    if (CurrentArea != nullptr)
    {
        return CurrentArea;
    }   
    return nullptr;
}

void APuzzleManager::TriggerEnd()
{
    if (FinalFade != nullptr)
    {
        UE_LOG(LogTemp, Display, TEXT("Final Fade Triggered"));
        FinalFade->SetActorHiddenInGame(false);
        FinalFade->SetActorEnableCollision(true);
        FinalFade->SetActorTickEnabled(true);
    }    
}




TArray<TSubclassOf<UPuzzlePoint>> APuzzleManager::LoadPuzzlePointBPs()
{
    TArray<TSubclassOf<UPuzzlePoint>> LoadedPPClasses;

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    FARFilter Filter;
    Filter.bRecursivePaths = true;
    Filter.PackagePaths.Add("/Game/Resources/PuzzlePoints/PuzzlePointsBPs");
    Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());


    TArray<FAssetData> AssetData;
    AssetRegistryModule.Get().GetAssets(Filter, AssetData);
    UE_LOG(LogTemp, Warning, TEXT("Found %d PP assets."), AssetData.Num());


    for (const FAssetData& Asset : AssetData)
    {
        UE_LOG(LogTemp, Display, TEXT("PPAssets has %d assets in for loop"), AssetData.Num());
        const FString GeneratedClassPath = Asset.GetTagValueRef<FString>(FName("GeneratedClass"));
        if (!GeneratedClassPath.IsEmpty())
        {
            UClass* AssetClass = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *GeneratedClassPath));
            if (AssetClass && AssetClass->IsChildOf(UPuzzlePoint::StaticClass()))
            {
                LoadedPPClasses.Add(AssetClass);
                UE_LOG(LogTemp, Display, TEXT("PuzzlePoint '%s' loaded from database and added to PPAssets."), *AssetClass->GetName());
            }
            else
            {
                UE_LOG(LogTemp, Display, TEXT("PuzzlePoint not added to PPAssets"));
            }
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("Generated Class path is empty"));
        }
    }

    PPLoaded = true;
    return LoadedPPClasses;
    
}

TArray<TSubclassOf<UItem>> APuzzleManager::LoadItemBPs()
{
    TArray<TSubclassOf<UItem>> LoadedItemClasses;

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    FARFilter Filter;
    Filter.bRecursivePaths = true;
    Filter.PackagePaths.Add("/Game/Resources/Items");

    TArray<FAssetData> AssetData;
    AssetRegistryModule.Get().GetAssets(Filter, AssetData);
    UE_LOG(LogTemp, Warning, TEXT("Found %d ITEM assets."), AssetData.Num());

    for (const FAssetData& Asset : AssetData)
    {
        const FString GeneratedClassPath = Asset.GetTagValueRef<FString>(FName("GeneratedClass"));
        if (!GeneratedClassPath.IsEmpty())
        {
            UClass* AssetClass = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *GeneratedClassPath));
            if (AssetClass && AssetClass->IsChildOf(UItem::StaticClass()))
            {
                LoadedItemClasses.Add(AssetClass);
                if (LoadedItemClasses.Contains(AssetClass))   
                {
                    UE_LOG(LogTemp, Display, TEXT("Item '%s' loaded from database."), *AssetClass->GetName());
                }
            }
        }
    }
  /*   UE_LOG(LogTemp, Display, TEXT("Broadcasting OnDatabaseLoaded."));
    OnDatabaseLoaded.Broadcast(); */
    ItemsLoaded = true;
    

    return LoadedItemClasses;
    
}

TArray<TSubclassOf<URule>> APuzzleManager::LoadRuleBPs()
{
    TArray<TSubclassOf<URule>> LoadedRuleClasses;


    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    FARFilter Filter;
    Filter.bRecursivePaths = true;
    Filter.PackagePaths.Add("/Game/Resources/Rules");

    TArray<FAssetData> AssetData;
    AssetRegistryModule.Get().GetAssets(Filter, AssetData);
    UE_LOG(LogTemp, Warning, TEXT("Found %d RULE assets."), AssetData.Num());

    for (const FAssetData& Asset : AssetData)
    {
        const FString GeneratedClassPath = Asset.GetTagValueRef<FString>(FName("GeneratedClass"));
        if (!GeneratedClassPath.IsEmpty())
        {
            UClass* AssetClass = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *GeneratedClassPath));
            if (AssetClass && AssetClass->IsChildOf(URule::StaticClass()))
            {
                LoadedRuleClasses.Add(AssetClass);
                UE_LOG(LogTemp, Display, TEXT("Rule '%s' loaded from database."), *AssetClass->GetName());
            }
        }
    }

    RulesLoaded = true;
    return LoadedRuleClasses;
    
}

TArray<TSubclassOf<UItemProperty>> APuzzleManager::LoadPropBPs()
{
    TArray<TSubclassOf<UItemProperty>> LoadedPropClasses;

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    FARFilter Filter;
    Filter.bRecursivePaths = true;
    Filter.PackagePaths.Add("/Game/Resources/VectorProps");

    TArray<FAssetData> AssetData;
    AssetRegistryModule.Get().GetAssets(Filter, AssetData);
    UE_LOG(LogTemp, Warning, TEXT("Found %d VECTORPROP assets."), AssetData.Num());

    for (const FAssetData& Asset : AssetData)
    {
        const FString GeneratedClassPath = Asset.GetTagValueRef<FString>(FName("GeneratedClass"));
        if (!GeneratedClassPath.IsEmpty())
        {
            UClass* AssetClass = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *GeneratedClassPath));
            if (AssetClass && AssetClass->IsChildOf(UItemProperty::StaticClass()))
            {
                LoadedPropClasses.Add(AssetClass);
                UE_LOG(LogTemp, Display, TEXT("VectorProp '%s' loaded from database."), *AssetClass->GetName());
            }
        }
    }

    PropsLoaded = true;
    return LoadedPropClasses;
}

TArray<UItem*> APuzzleManager::GetItemsInWorld()
{
    UWorld* World = GetWorld();
    TArray<UItem*> ItemsInWorld;

    if (World != nullptr)
    {
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* Actor = *It;
            UGameItem* GameItem = Actor->FindComponentByClass<UGameItem>();
            if (GameItem != nullptr && GameItem->DbItem != nullptr)
            {
                ItemsInWorld.Add(GameItem->DbItem);
            }
        }
    }
    return ItemsInWorld;
}

TArray<UGameItem*> APuzzleManager::GetGameItemsInWorld()
{
    UWorld* World = GetWorld();
    TArray<UGameItem*> GameItemsInWorld;
    UItemProperty* InInventory = NewObject<UItemProperty>(this, UItemProperty::StaticClass());
    InInventory->Type = EItemProperty::BoolProperty;
    InInventory->Name = TEXT("InInventory");
    if (World != nullptr)
    {
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* Actor = *It;
            if (!IsValid(Actor)) continue;
            UGameItem* GameItem = Actor->FindComponentByClass<UGameItem>();
            if (GameItem != nullptr && IsValid(GameItem->DbItem) && !GameItem->DbItem->HasProperty(InInventory))
            {
                GameItemsInWorld.Add(GameItem);
            }
        }
    }
    return GameItemsInWorld;
}

bool APuzzleManager::CheckIfPuzzleToBeGenerated()
{
    if (ActivePPs >= MaxActivePuzzles + 1)
    {
        return false;
    }

    //For demo only
    else if (CompletedPuzzles >= MaxPuzzles)
    {
        return false;
    }

    else
    {
        return true;
    }
}

void APuzzleManager::ActivatePuzzlePoint(AGamePuzzlePoint* PP)
{
    PP->IsActive = true;
    if (PP->IsActive)
    {
        UE_LOG(LogTemp, Warning, TEXT("%s activated"), *PP->Name);
    }
    
}

TArray<AGamePuzzlePoint*> APuzzleManager::GetPPsInWorld()
{
    UWorld* World = GetWorld();
    TArray<AGamePuzzlePoint*> PPsInWorld;
    for (TActorIterator<AGamePuzzlePoint> It(World); It; ++It)
    {
        AGamePuzzlePoint* GPP = *It;
        if (GPP != nullptr)
        {
            PPsInWorld.Add(GPP);
        }
    }
    return PPsInWorld;
}

void APuzzleManager::ActivateProperties()
{
    AllItems = GetAllItems();
    for (UItem* Item : AllItems)
    {
        Item->ToPropPtrs();
        SetupItemVector(Item); 
    }

    AllProps = GetAllProps();
    for (UItemProperty* Prop : AllProps)
    {
        SetupPropertyVector(Prop);
    }
}

void APuzzleManager::SetupItemVector(UItem* Item) //check this in relation to 6d vector
{
    if (Item)
    {
        if (Item->TensionArray.Num() == 6 && Item->TensionVector.Tension.Num() == 6)
        {
            UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: TensionArray has %d and TensionVector has %d"), Item->TensionArray.Num(), Item->TensionVector.Tension.Num());
            for (int i = 0; i < 6; i++)
            {
                Item->TensionVector.Tension[i] = Item->TensionArray[i];
                //Item->TensionArray[1] = 1.0f;
                UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: %s TensionArray[%d] is %lf"), *Item->Name, i, Item->TensionArray[i]);
                if (Item->TensionVector.Tension[i] == Item->TensionArray[i])
                {
                    UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: %s Vector %lf = Array %lf"), *Item->Name, Item->TensionVector.Tension[i], Item->TensionArray[i])
                }
                else
                {
                    UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: %s Vector %lf != Array %lf"), *Item->Name, Item->TensionVector.Tension[i], Item->TensionArray[i])
                }
            }
        }
    } 
}

void APuzzleManager::SetupPropertyVector(UItemProperty* Prop) //check this in relation to 6d vector
{
    if (Prop)
    {
        if (Prop->TensionArray.Num() == 6 && Prop->TensionVector.Tension.Num() == 6)
        {
            UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: TensionArray has %d and TensionVector has %d"), Prop->TensionArray.Num(), Prop->TensionVector.Tension.Num());
            for (int i = 0; i < 6; i++)
            {
                Prop->TensionVector.Tension[i] = Prop->TensionArray[i];
                Prop->TensionArray[1] = 1.0f;
                UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: %s %s TensionArray[%d] is %lf"), *Prop->Name, *Prop->Value, i, Prop->TensionArray[i]);
                if (Prop->TensionVector.Tension[i] == Prop->TensionArray[i])
                {
                    UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: %s %s Vector %lf = Array %lf"), *Prop->Name, *Prop->Value, Prop->TensionVector.Tension[i], Prop->TensionArray[i])
                }
                else
                {
                    UE_LOG(LogTemp, Display, TEXT("TENSIONTEST: %s %s Vector %lf != Array %lf"), *Prop->Name, *Prop->Value, Prop->TensionVector.Tension[i], Prop->TensionArray[i])
                }
            }
        }
    }
}

ASPHINX_DevPlayerController* APuzzleManager::ReturnPC()
{
    ASPHINX_DevPlayerController* SDPC = Cast<ASPHINX_DevPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));

    if (SDPC)
    {
        return SDPC;
    }

    return nullptr;
}

void APuzzleManager::PrintLeaves()
{
    for (TPair<UPuzzlePoint*, FRulesStruct>& Pair : Leaves)
    {
        FRulesStruct* FoundLeavesRules = &Pair.Value;
        UE_LOG(LogTemp, Warning, TEXT("RulesArray size for PP %p is %d"), Pair.Key, FoundLeavesRules->RulesArray.Num());
        UPuzzlePoint* PP = Pair.Key;
        if (PP)
        {
            UE_LOG(LogTemp, Warning, TEXT("PP in PrintLeaves is valid"));
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("PP in PrintLeaves is null"));
            continue;
        }


        
        if (FoundLeavesRules)
        {
            //UE_LOG(LogTemp, Warning, TEXT("FoundLeavesRules in RulesFor is valid and is %s"), *FoundLeavesRules->RulesArray[1]->Action);
            for (URule* Rule: FoundLeavesRules->RulesArray) 
            {
                if (Rule && Rule->Inputs.Num() > 0)
                {
                    //AddApplicableRule(Rule, GameItem, Rules);
                    UE_LOG(LogTemp, Warning, TEXT("Rule %s in PrintLeaves found and added to RulesArray"), *Rule->Action);
                }    
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("PrintLeaves called but no rules found"));
                } 
            }
        }    
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("FoundLeavesRules in PrintLeaves is null"));
            //RulesFor(GameItem);
            continue;
        }
        
    }
}

void APuzzleManager::PopulateRulePointers()
{
    for (TSubclassOf<URule> Rule : RuleAssets)
    {
        if (Rule)
        {
            URule* RulePtr = NewObject<URule>(this, Rule);
            if (RulePtr)
            {
                RulePtr->InitialiseRule();
                RulePointers.Add(RulePtr);
                UE_LOG(LogTemp, Display, TEXT("Rule %s added to RulesPointers"), *RulePtr->ToPMString());
            }
        }
        
    }
}

void APuzzleManager::PrintAllRules()
{
    for (URule* Rule : RulePointers)
    {
        UE_LOG(LogTemp, Display, TEXT("%s"), *Rule->ToPMString());
        //UKismetSystemLibrary::PrintString(GEngine->GetWorld(), *Rule->ToPMString());
    }
}

void APuzzleManager::InitialisePPPtrs()
{
    UE_LOG(LogTemp, Display, TEXT("InitialisePPPtrs PPAssets has %d assets"), PPAssets.Num());
    for (TSubclassOf<UPuzzlePoint> PP : PPAssets)
    {
        if (PP)
        {
            UPuzzlePoint* Pointer = NewObject<UPuzzlePoint>(this, PP);
            if (Pointer)
            {
                PuzzlePointPtrs.Add(Pointer);
                UE_LOG(LogTemp, Display, TEXT("PP pointer %s initialised, has %d goals"), *Pointer->Name, Pointer->PuzzleGoalsPtrs.Num());
            }
            else
            {
                UE_LOG(LogTemp, Display, TEXT("PuzzlePointPtr not initialised"));
            }
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("PP from assets is not valid"));
        } 
    }
}

void APuzzleManager::SetupDbItemsOnStart()
{
    UE_LOG(LogTemp, Warning, TEXT("SetupDbItemsOnStart called"));
    UWorld* World = GetWorld();
    if (World != nullptr)
    {
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* Actor = *It;
            UGameItem* GameItem = Actor->FindComponentByClass<UGameItem>();
            if (GameItem)
            {
                UE_LOG(LogTemp, Warning, TEXT("GameItem %s found by SetupDbItemsOnStart"), *GameItem->Name);
                GameItem->SetupDbItem();
            }
        }
    }
    
}

TArray<URule*> APuzzleManager::GetRulePointers()
{
    return RulePointers;
}


TArray<AGamePuzzlePoint*> APuzzleManager::GetGPPsInViewport()
{
    TArray<AGamePuzzlePoint*> FoundGPPs;
    UWorld* World = GetWorld();
    if (!World) return FoundGPPs;

    APlayerController* NPlayerController = World->GetFirstPlayerController();
    if (!NPlayerController) return FoundGPPs;

    FVector CameraLocation;
    FRotator CameraRotation;
    NPlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);

    int32 ViewportSizeX, ViewportSizeY;
    NPlayerController->GetViewportSize(ViewportSizeX, ViewportSizeY);

    FSceneViewFamily::ConstructionValues ViewFamilyInit(
        NPlayerController->GetLocalPlayer()->ViewportClient->Viewport,
        World->Scene,
        NPlayerController->GetLocalPlayer()->ViewportClient->EngineShowFlags);

    FSceneViewFamilyContext ViewFamily(ViewFamilyInit);

    FSceneViewInitOptions ViewInitOptions;
    ViewInitOptions.SetViewRectangle(FIntRect(0, 0, ViewportSizeX, ViewportSizeY));
    ViewInitOptions.ViewFamily = &ViewFamily;
    ViewInitOptions.ViewOrigin = CameraLocation;
    ViewInitOptions.ViewRotationMatrix = FInverseRotationMatrix(CameraRotation) *
                                         FMatrix(FPlane(0, 0, 1, 0), FPlane(1, 0, 0, 0),
                                                 FPlane(0, 1, 0, 0), FPlane(0, 0, 0, 1));
    ViewInitOptions.ProjectionMatrix = FReversedZPerspectiveMatrix(
        FMath::Max(0.001f, NPlayerController->PlayerCameraManager->GetFOVAngle()), 1.0f,
        GNearClippingPlane, GNearClippingPlane);

    FSceneView* View = new FSceneView(ViewInitOptions);

    FConvexVolume ViewFrustum;
    GetViewFrustumBounds(ViewFrustum, View->ViewMatrices.GetViewProjectionMatrix(), true);

    for (TActorIterator<AGamePuzzlePoint> ActorItr(World); ActorItr; ++ActorItr)
    {
        AGamePuzzlePoint* Actor = *ActorItr;
        if (!IsValid(Actor) || !Actor->SphereComponent) continue;

        FBoxSphereBounds Bounds = Actor->SphereComponent->Bounds;
        //DrawDebugSphere(World, Bounds.Origin, Bounds.SphereRadius, 12, FColor::Red, false, 1.0f);
        UE_LOG(LogTemp, Warning, TEXT("GPP %s Bounds: Origin=%s, Radius=%f"), 
            *Actor->GetName(), *Bounds.Origin.ToString(), Bounds.SphereRadius);

        float DistanceToCamera = FVector::Dist(CameraLocation, Bounds.Origin);
        if (DistanceToCamera < 1000.0f)
        {
            UE_LOG(LogTemp, Display, TEXT("GPP %s within test distance"), *Actor->GetName());
            FoundGPPs.Add(Actor);
            continue;
        }

        FVector ForwardVector = CameraRotation.Vector();
        FVector ToGPP = (Bounds.Origin - CameraLocation).GetSafeNormal();
        float DotProduct = FVector::DotProduct(ForwardVector, ToGPP);

        if (DotProduct > 0.5f)
        {
            if (ViewFrustum.IntersectSphere(Bounds.Origin, Bounds.SphereRadius))
            {
                FVector2D ScreenPosition;
                if (NPlayerController->ProjectWorldLocationToScreen(Bounds.Origin, ScreenPosition))
                {
                    int32 ViewportSizeX1, ViewportSizeY1;
                    NPlayerController->GetViewportSize(ViewportSizeX1, ViewportSizeY1);

                    if (ScreenPosition.X >= 0 && ScreenPosition.X <= ViewportSizeX1 &&
                        ScreenPosition.Y >= 0 && ScreenPosition.Y <= ViewportSizeY1)
                    {
                        FHitResult HitResult;
                        FCollisionQueryParams Params;
                        Params.AddIgnoredActor(PlayerController->GetPawn());
                        Params.AddIgnoredActor(Actor);  
                        if (World->LineTraceSingleByChannel(
                                HitResult, CameraLocation, Actor->GetActorLocation(), ECC_Visibility, Params))
                        {
                            if (HitResult.GetActor() == Actor)
                            {
                                FoundGPPs.Add(Actor); 
                                UE_LOG(LogTemp, Display, TEXT("GPP %s successfully detected"), *Actor->GetName());
                            }
                        }
                    }
                }
            }
        }
    }

    return FoundGPPs;
}

bool APuzzleManager::IsGPPInViewport()
{
    UE_LOG(LogTemp, Display, TEXT("IsGPPInViewport called"));
    TArray<AGamePuzzlePoint*> FoundGPPs;
    FoundGPPs = GetGPPsInViewport();
    UE_LOG(LogTemp, Display, TEXT("FoundGPPs has %d GPPs"), FoundGPPs.Num());
    for (AGamePuzzlePoint* GPP : FoundGPPs)
    {
        UE_LOG(LogTemp, Display, TEXT("In for loop, GPP is %s and GPPToFind is %s"), *GPP->Name, *GPPToFind->Name);
        if (GPP && GPPToFind)
        {
            UE_LOG(LogTemp, Display, TEXT("Both GPP and GPPToFind are valid"));
            if (GPP->Name == GPPToFind->Name)
            {
                UE_LOG(LogTemp, Display, TEXT("GPP found in viewport"));
                return true;
            }
            
        }
    }
    return false;
}

void APuzzleManager::RetryIsGPPInViewport()
{
    UE_LOG(LogTemp, Display, TEXT("RetryIsGPPInViewport called"));
    if (!IsGPPInViewport())
    {
        UE_LOG(LogTemp, Display, TEXT("GPPToFind is valid"));
        DeactivatePuzzlePoint(GPPToFind);

        if (RuleToFind)
        {
            UE_LOG(LogTemp, Display, TEXT("RuleToFind is valid in Retry"));
            RulePPs.Remove(RuleToFind->ToPMString());
        }
        else
        {
            UE_LOG(LogTemp, Display, TEXT("RuleToFind is null in RetryGGPInViewport"));
        }

        
        --ActiveGeneratedPuzzles;
        UE_LOG(LogTemp, Display, TEXT("ActiveGeneratedPuzzles is %d"), ActiveGeneratedPuzzles);
        GPPToFind = nullptr;
        RuleToFind = nullptr;
    }
    else
    {
        FTimerDelegate TimerDel;
		TimerDel.BindUFunction(this, FName("RetryIsGPPInViewport"), GPPToFind);
		FTimerHandle TimerHandle;
		GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDel, 2.0f, false);
    }
    
}



/* TArray<UItem*> APuzzleManager::FindDbItemsFor(UTerm* Term, TArray<UArea*> NewAccessibleAreas, TArray<UItem*> ItemsInLevel)
{
    TArray<UItem*> MatchingItems;
    for (TSubclassOf<UItem> DbItem : ItemAssets)
    {
        if (DbItem != nullptr)
        {
            UItem* DbItemPtr = NewObject<UItem>(this, DbItem);
            if (DbItemPtr && DbItemPtr->Matches(Term) && DbItemPtr->IsAccessible(AccessibleAreas, ItemsInLevel))
            {
                MatchingItems.Add(DbItemPtr);
            }
        }
    }
    return MatchingItems;
} */



/* TArray<TSubclassOf<UArea>> APuzzleManager::LoadAreaBPs()
{
    TArray<TSubclassOf<UArea>> LoadedAreaClasses;

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    FARFilter Filter;
    Filter.bRecursivePaths = true;
    Filter.PackagePaths.Add("/Game/Resources/Areas");

    TArray<FAssetData> AssetData;
    AssetRegistryModule.Get().GetAssets(Filter, AssetData);
    UE_LOG(LogTemp, Warning, TEXT("Found %d AREA assets."), AssetData.Num());

    for (const FAssetData& Asset : AssetData)
    {
        const FString GeneratedClassPath = Asset.GetTagValueRef<FString>(FName("GeneratedClass"));
        if (!GeneratedClassPath.IsEmpty())
        {
            UClass* AssetClass = Cast<UClass>(StaticLoadObject(UClass::StaticClass(), nullptr, *GeneratedClassPath));
            if (AssetClass && AssetClass->IsChildOf(UArea::StaticClass()))
            {
                LoadedAreaClasses.Add(AssetClass);
                UE_LOG(LogTemp, Display, TEXT("Area '%s' loaded from database."), *AssetClass->GetName());
            }

        }
    }

    return LoadedAreaClasses;
} */

/* 
void APuzzleManager::FindLeaves(URule* Parent, UArea* Area)
{
    if (Parent->Children.Num() == 0)
    {
        UE_LOG(LogTemp, Display, TEXT("Rule %s has no children"), *Parent->ToString());
        Leaves.FindOrAdd(Area).RulesArray.Add(Parent);
    }
    else
    {
        FRulesStruct* FoundRulesStruct = Leaves.Find(Area);
        if (FoundRulesStruct && !FoundRulesStruct->RulesArray.Contains(Parent))
        {
            FoundRulesStruct->RulesArray.Add(Parent);
        }
        for (URule* Child : Parent->Children)
        {
            if (Child != nullptr)
            {
                FindLeaves(Child, Area);
            }
        }
    }
} */

/* void APuzzleManager::GenerateForArea(UArea* Area)
{
    if (Area != nullptr)
    {
        Area->AreaObject->SetActorHiddenInGame(false);
        Area->AreaObject->SetActorEnableCollision(true);
        Area->AreaObject->SetActorTickEnabled(true);
        UE_LOG(LogTemp, Display, TEXT("%s area set to Active"), *Area->Name);
    }
    

    URule* Root = Generator->GeneratePuzzleStartingFrom(Area, AccessibleAreas);
    FRulesStruct NewRules;
    Leaves.Add(Area, NewRules);
    PuzzleRules.Add(Area, NewRules);
    FindLeaves(Root, Area);
    CurrentArea = Area;
    
} */


/* TArray<UArea*> APuzzleManager::GetAllAreas()
{
    TArray<UArea*> Objects;
    for (TSubclassOf<UArea> AssetClass : AreaAssets)
    {
        if (AssetClass != nullptr)
        {
            UArea* NewArea = NewObject<UArea>(this, AssetClass);
            if (NewArea)
            {
                Objects.Add(NewArea);
            }
        }
    }
    return Objects;
} */

  //Area
    //AreaAssets = LoadAreaBPs();

        //GenerateForArea(StartArea);


/* void APuzzleManager::ExecuteRule(URule* Rule, UArea* Area)
{
    FRulesStruct* FoundLeavesRules = Leaves.Find(Area);
    if (FoundLeavesRules->RulesArray.Contains(Rule))
    {
        UE_LOG(LogTemp, Display, TEXT("Execute: %s"), *Rule->Parent->Outputs[0]->Name);
        FoundLeavesRules->RulesArray.Remove(Rule);
        if (Rule->Parent->Parent != nullptr)
        {
            URule* Parent = Rule->Parent;
            Parent->Children.Remove(Rule);
            if (Parent->Children.Num() == 0)
            {
                FoundLeavesRules->RulesArray.Add(Parent);
                if (Parent->bAutomatic)
                {
                    UWorld* World = GetWorld();
                    UGameItem::ExecuteRule(World, Parent, true, Parent->Inputs[0]->GameItem);
                }
            }
        }
        else
        {
            if (Area->IsFinal())
            {
                TriggerEnd();
            }
            else
            {
                for (UArea* ConnectedArea : Area->ConnectedTo)
                {
                    if (ConnectedArea != nullptr)
                    {
                            UE_LOG(LogTemp, Display, TEXT("Attempting to generate puzzle for: %s"), *ConnectedArea->Name);
                            GenerateForArea(ConnectedArea);
                    }
                }
            }
        }
    }
} */