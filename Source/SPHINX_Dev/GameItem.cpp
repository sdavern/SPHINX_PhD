// Fill out your copyright notice in the Description page of Project Settings.
#include "GameItem.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "Components/WidgetComponent.h"
#include "InventoryManager.h"
#include "PlayerPawn.h"
#include "ActionMenu.h"
#include "SpawnPoint.h"
#include "Avatar.h"
#include "PuzzleManager.h"
#include "Generator.h"
// Sets default values
UGameItem::UGameItem()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryComponentTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void UGameItem::BeginPlay()
{
	Super::BeginPlay();
	SetupDbItem(); //called in PM instead as GameItem initialises before PM
	
	
}

APuzzleManager* UGameItem::GetPuzzleManager()
{
	UWorld* World = GetWorld();
	if (World != nullptr)
	{
		for (TActorIterator<APuzzleManager> It(World); It; ++It)
    	{
        	APuzzleManager* FoundActor = *It;
			return FoundActor;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("PuzzleManager not found."));
	return nullptr;
}

void UGameItem::SetupDbItem()
{
	if (APuzzleManager* Manager = GetPuzzleManager())
    {
        DbItem = Manager->GetObject(Name);
        if (DbItem)
        {
            UE_LOG(LogTemp, Display, TEXT("SETUPDBITEM: DbItem for %s successfully retrieved."), *Name);
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("SETUPDBITEM: Failed to retrieve DbItem for %s."), *Name);
        }
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("PuzzleManager instance not found."));
    }

    if (DbItem != nullptr)
    {
        Properties = DbItem->Properties;
    }
}

void UGameItem::Setup(FString NewName, UItem* NewDbItem)
{
	if (NewName.IsEmpty() || NewDbItem == nullptr)
    {
        UE_LOG(LogTemp, Warning, TEXT("Setup called with invalid parameters."));
        return;
    }
	this->Name = NewName;
	this->DbItem = NewDbItem;
	Properties = this->DbItem->Properties;
}


UGameItem* UGameItem::Copy(UGameItem* Original, UObject* Outer)
{
    if (Original == nullptr || Outer == nullptr)
    {
        return nullptr;
    }

    UGameItem* CopiedItem = NewObject<UGameItem>(Outer, Original->GetClass());
    if (CopiedItem)
    {
        CopiedItem->Setup(Original->Name, Original->DbItem);
    }

    return CopiedItem;
}

void UGameItem::Spawn(UGameItem* Item)
{
	
	if (Item != nullptr)
	{
		AActor* OwnerActor = Item->GetOwner();
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = OwnerActor;
  	  	SpawnParams.Instigator = OwnerActor->GetInstigator();
		AActor* SpawnedActor = GetWorld()->SpawnActor<AActor>(OwnerActor->GetClass(), OwnerActor->GetActorLocation(), OwnerActor->GetActorRotation(), SpawnParams);
	}
	
}



void UGameItem::OnGameItemClicked(UActionMenu* ActionMenu)
{
	//bool NoAction = true;
	AInventoryManager* InventoryManager = AInventoryManager::GetInstance();
	UGameItem* HitGameItem = InventoryManager->HitGameItem;
	UE_LOG(LogTemp, Display, TEXT("OnGameItemClicked for %s"), *Name);

	for (UItemProperty* Prop : Properties)
	{
		if (Prop)
		{
			UE_LOG(LogTemp, Display, TEXT("Has property %s %s"), *Prop->Value, *Prop->Name);
		}
	}

	if (HitGameItem->IsInitNPC) UE_LOG(LogTemp, Display, TEXT("ONGICLICKED: HitGameItem is InitNPC"));
	
	APuzzleManager* Instance = APuzzleManager::GetInstance();

	TArray<URule*> ButtonRules;

	if (ActionMenu && Instance->PlayerController->ActionMenuOpen == false)
	{
		Instance->PlayerController->CreateActionMenu();
	} 
	
	if (Instance && ActionMenu)
	{
		/* for (int32 i = 0; i < ActionMenu->ActionButtons.Num(); i++)
		{
			if (ActionMenu->ActionButtons.IsValidIndex(i))
			{
				ActionMenu->ActionButtons[i]->SetIsEnabled(false);
			}
		} */

		ActionMenu->DeactivateActionMenu();
		ActionMenu->ActivateActionMenu();
		ActionMenu->RefreshBackBottom(0);
		Instance->ReturnLeaves();
		//UE_LOG(LogTemp, Warning, TEXT("OnGameItemClicked PM instance is valid, this is %s"), *this->Name);

		TArray<URule*> Rules = Instance->RulesFor(this); //returns all rules (SPHINX3Mode) or rules for active puzzles (!SPHINX3Mode)
		if (Rules.Num() > 0)
		{
			for (URule* PuzzleRule : Rules)
			{
				//UE_LOG(LogTemp, Error, TEXT("Rule %s is in RulesFor(%s)"), *PuzzleRule->Action, *this->Name);
				//UE_LOG(LogTemp, Display, TEXT("Checking Rule %s fulfilled by %s ? %s"), *PuzzleRule->ToString(), *this->Name, (RuleFulfilled(PuzzleRule) ? TEXT("True") : TEXT("False")));
				if (PuzzleRule && RuleFulfilled(PuzzleRule)) //checks if gameitem fulfills rule from list of rules from active puzzles
				{
					FString RuleString = PuzzleRule->GetRuleAsString();
					UE_LOG(LogTemp, Display, TEXT("ONGICLICKED: Rule added to button rules %s"), *RuleString);
					ButtonRules.Add(PuzzleRule); //if in SPHINX3Mode, will add all rules relevant to gameitem
            	}
				if (PuzzleRule->Action == TEXT("Kill")) UE_LOG(LogTemp, Display, TEXT("ONGICLICKED: Action is Kill"));
				if (PuzzleRule->Action == TEXT("Kill") && HitGameItem->IsInitNPC || PuzzleRule->Action == TEXT("Kill") && HitGameItem->IsHighLevelNPC)
				{
					ButtonRules.Remove(PuzzleRule);
				}
			}

			if (ActionMenu->ActionButtons.Num() == 0)
			{
				UE_LOG(LogTemp, Display, TEXT("ActionMenu has no ActionButtons"));
				return;
			}

			for (int i = 0; i <= ButtonRules.Num() - 1; i++)
			{
				UE_LOG(LogTemp, Display, TEXT("ONGICLICKED: ButtonRules.Num() is %d"), ButtonRules.Num());
				if (ActionMenu && !ActionMenu->ActionButtons.IsValidIndex(i))
				{
					UE_LOG(LogTemp, Display, TEXT("ONGICLICKED: Too many rules, not enough buttons in action menu"));
					break;
				}

				if (ActionMenu && ActionMenu->ActionButtons[i])
				{
					UE_LOG(LogTemp, Error, TEXT("ActionButton is being initialized"));
					ActionMenu->ActionButtons[i]->RemoveBinding();
					FString FormattedText = ActionMenu->ActionButtons[i]->AddSpacesBeforeCaps(ButtonRules[i]->Action);
					ActionMenu->ActionButtons[i]->ActionText->SetText(FText::FromString(FormattedText));
                	ActionMenu->ActionButtons[i]->InitializeButton(this, ButtonRules[i]);
				}
				
			}

			if (ActionMenu && ActionMenu->BackBottom)
			{
				ActionMenu->RefreshBackBottom(ButtonRules.Num());
			}

		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("Couldn't find any rules"));
		}
		 
	}
		//Need to set NoAction on Player instance to NoAction from this. 

}

void UGameItem::ExecuteRule(URule* Rule) //need to handle spawning based on supertype
{
	AInventoryManager* Inventory = AInventoryManager::GetInstance();


	if (Rule->Action == TEXT("PickUp"))
	{
		Inventory->AddItemToInventory(this);
	}

	if (Rule->Action == TEXT("Drop"))
	{
		Inventory->DeselectItemFromInventory(this);
		Inventory->RemoveItemFromInventory(this);
	}

	if (Rule->Action == TEXT("Select"))
	{
		Inventory->SelectItemFromInventory(this);
	}

	if (Rule->Action == TEXT("Deselect"))
	{
		Inventory->DeselectItemFromInventory(this);
	}

	if (Rule->Action == TEXT("TakeOut"))
	{
		this->ContainedValue->GetOwner()->SetActorHiddenInGame(false);
		this->ContainedValue->GetOwner()->SetActorEnableCollision(true);
		this->ContainedValue->GetOwner()->SetActorTickEnabled(true);
		this->ContainedValue = nullptr;
		this->GetProperty("Contains")->RemoveProperty();
	}
	UWorld* World = GetWorld();
	if (World)
	{
		UItemProperty* NewProperty = NewObject<UItemProperty>(this, UItemProperty::StaticClass());
		UE_LOG(LogTemp, Display, TEXT("Switching to second ExecuteRule in GameItem"));
		ExecuteRule(World, Rule, true, this, NewProperty);
	}
	
}

void UGameItem::ExecuteRule(UWorld* World, URule* ExecutableRule, bool Full, UGameItem* GameI, UItemProperty* PropForInfo)
{
	//UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Prior to GI, Input[0]->GameItem is %s"), *ExecutableRule->Inputs[0]->GameItem->Name);
	TArray<AActor*> ObjectsToDestroy;
	TArray<AActor*> ObjectsToKeep;
	TArray<UGameItem*> ItemsToDestroy;
	AInventoryManager* Inventory = AInventoryManager::GetInstance();
	APuzzleManager* PMInstance = APuzzleManager::GetInstance();
	URule* Rule = ExecutableRule;
	
	//Rule->ToInputsPtr();
	//Rule->ToOutputsPtr();
	//Rule->GetDbItems();
	
	//UGameItem* HeldItem = PMInstance->Player->HeldGameItem->FindComponentByClass<UGameItem>();
	
	UGameItem* HeldItem = Inventory->SelectedItem;
	UGameItem* HitGameItem = Inventory->HitGameItem;

	//HeldItem->SetupDbItem();
	//HitGameItem->SetupDbItem();

	if (HeldItem && !HitGameItem)
	{
		UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem->ExecuteRule HeldItem && HitGameItem is not valid"));
		return;
	}
	else
	{
		//UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: HitGameItem is %s and HeldGameItem is %s"), *HitGameItem->Name, *HeldItem->Name);
	}
	
	//UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: %s has %d properties, Rule has %d inputs"), *Rule->Inputs[0]->GameItem->Name, Rule->Inputs[0]->GameItem->Properties.Num(), Rule->Inputs.Num());
	//UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: Rules inputs are %s and %s"), *Rule->Inputs[0]->Name, *Rule->Inputs[1]->Name);
	UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: HeldItem is valid, beginning ExecuteRule"));
	//UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: Input[0] is %s and has GameItem %s, the rule has %d outputs"), *Rule->Inputs[0]->Name, *Rule->Inputs[0]->GameItem->Name, Rule->Outputs.Num());
	for (int32 i = 0; i < Rule->Inputs.Num(); i++)
	{
		UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: For loop for inputs"));
		if (!Rule->Inputs.IsValidIndex(i) || !Rule->Inputs[i])
		{
			continue;
		}
		//UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Rule %s has input %s at [%d]"), *Rule->Action, *Rule->Inputs[i]->Name, i);
		bool Found = false;
		for (UTerm* Output : Rule->Outputs)
		{
			if (Output && Output->Name == Rule->Inputs[i]->Name)
			{
				UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Output equals rule input, Found = true"));
				Found = true;
				Output->GameItem = Rule->Inputs[i]->GameItem;
				if (Rule->Inputs[i]->GameItem)
				{
					ObjectsToKeep.Add(Rule->Inputs[i]->GameItem->GetOwner());
				}
				break;
			}
		}

		//UE_LOG(LogTemp, Display, TEXT("Input Item at %d : %s of rule %s"), i, *Rule->Inputs[i]->ToString(), *Rule->ToString());
		
		if (Rule)
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Rule is valid"));
			if (Rule->Inputs[i])
			{
				//UE_LOG(LogTemp, Display, TEXT("Inputs are valid, input is %s"), *Rule->Inputs[i]->Name);
					//DbItem needs to be set for each input
					if (Rule->Inputs[i]->GameItem)
					{
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem %s is valid, erasing"), *Rule->Inputs[i]->GameItem->Name);
						Rule->Inputs[i]->GameItem = nullptr;
					}
					
					
					if (!Rule->Inputs[i]->GameItem && Rule->Inputs[i]->Name == TEXT("Player"))
					{
						UGameItem* PlayerGI = PMInstance ? PMInstance->GetPlayer() : nullptr;
						if (PlayerGI)
						{
							Rule->Inputs[i]->GameItem = PlayerGI;
						}
					}

					if (!Rule->Inputs[i]->GameItem && Rule->Inputs[i]->Name == TEXT("NPC"))
					{
						UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: GameItem for input %s is not valid but input is NPC"), *Rule->Inputs[i]->Name);
						if (HitGameItem)
						{
							UE_LOG(LogTemp, Display, TEXT("HitGameItem is %s"), *HitGameItem->Name);
							Rule->Inputs[i]->GameItem = HitGameItem;
							if (Rule->Inputs[i]->GameItem)
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Check1 Now GameItem %s is valid"), *Rule->Inputs[i]->GameItem->Name);
							}
							else
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem %s is still not valid"), *Rule->Inputs[i]->Name);
							}
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: HitGameItem is not valid"));
						}
					}
					else if (HitGameItem && !Rule->Inputs[i]->GameItem && Rule->Inputs[i]->Name == HitGameItem->Name) //this should be the fix
					{
						UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: GameItem for input %s is not valid and is not NPC"), *Rule->Inputs[i]->Name);
						if (HitGameItem)
						{
							UE_LOG(LogTemp, Display, TEXT("HitGameItem is %s"), *HitGameItem->Name);
							Rule->Inputs[i]->GameItem = HitGameItem;
							if (Rule->Inputs[i]->GameItem)
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Check 2 Now GameItem %s is valid"), *Rule->Inputs[i]->GameItem->Name);
							}
							else
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem %s is still not valid"), *Rule->Inputs[i]->Name);
							}
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: HitGameItem is not valid"));
						}
					} 
					else if (HitGameItem && !Rule->Inputs[i]->GameItem && HitGameItem->DbItem && HitGameItem->DbItem->GetSuperTypes().Contains(Rule->Inputs[i]->Name))
					{
						UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: GameItem for input %s is not valid and is not NPC"), *Rule->Inputs[i]->Name);
						if (HitGameItem)
						{
							Rule->Inputs[i]->GameItem = HitGameItem;
							if (Rule->Inputs[i]->GameItem)
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Check3 Now GameItem %s is valid and equals HitGameItem"), *Rule->Inputs[i]->GameItem->Name);
							}
							else
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem %s is still not valid"), *Rule->Inputs[i]->Name);
							}
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: HitGameItem is not valid"));
						}
					}
					else if (HeldItem && !Rule->Inputs[i]->GameItem && HeldItem->DbItem && HeldItem->DbItem->GetSuperTypes().Contains(Rule->Inputs[i]->Name))
					{
						UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: GameItem for input %s is not valid and is not NPC"), *Rule->Inputs[i]->Name);
						if (HeldItem)
						{
							Rule->Inputs[i]->GameItem = HeldItem;
							if (Rule->Inputs[i]->GameItem)
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Check4 Now GameItem %s is valid and equals HeldItem"), *Rule->Inputs[i]->GameItem->Name);
							}
							else
							{
								UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem %s is still not valid"), *Rule->Inputs[i]->Name);
							}
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: HitGameItem is not valid"));
						}
					}
					else
					{
						if (!HeldItem)
						{
							UE_LOG(LogTemp, Display, TEXT("HeldItem is null"));
						}
						else if (!HeldItem->DbItem)
						{
							UE_LOG(LogTemp, Display, TEXT("HeldItem DbItem is null"));
						}

						if (!HitGameItem)
						{
							UE_LOG(LogTemp, Display, TEXT("HitGameItem is null"));
						}
						else if (!HitGameItem->DbItem)
						{
							UE_LOG(LogTemp, Display, TEXT("HitGameItem DbItem is null"));
						}
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem %s is not valid"), *Rule->Inputs[i]->Name); //fault is here
					}
			}
		}

		if (!Rule->Inputs.IsValidIndex(i) || !Rule->Inputs[i])
		{
			continue;
		}

		if (!Rule->Inputs[i]->DbItem)
		{
			continue;
		}



		if (!Found && !Rule->Inputs[i]->DbItem->IsIndestructible && Rule->Inputs[i]->Name != TEXT("Player"))
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Destroying: %s"), *Rule->Inputs[i]->Name);
			if (GameI) UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameI = %s"), *GameI->Name);
			if (GameI->GetOwner()) UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameI %s owner is valid") ,*GameI->Name);
			if (Rule->Inputs.Num() == 1)
			{
				AActor* Actor = GameI->GetOwner();
				if (!Actor) UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Actor for %s is null"), *GameI->Name);
				ObjectsToDestroy.Add(GameI->GetOwner());
				ItemsToDestroy.Add(GameI);
				UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: %s added to ObjectsToDestroy"), *GameI->Name);
			}  
			else
			{
				if (HeldItem)
				{
					if (Rule->Inputs[i]->Name == HeldItem->Name)
					{
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: 1ObjectsToDestroy has %d items"), ObjectsToDestroy.Num());
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Adding HeldItem %s to ObjectsToDestroy"), *HeldItem->Name);
						if (PMInstance->Player->HeldGameItem) UE_LOG(LogTemp, Display, TEXT("PMInstance->Player->HeldGameItem is valid"));
						ObjectsToDestroy.Add(HeldItem->GetOwner());
						ItemsToDestroy.Add(HeldItem);
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: 2ObjectsToDestroy has %d items"), ObjectsToDestroy.Num());
						if (!ObjectsToDestroy[0]) UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: OTD 0 is null"));

					}
				}
				else
				{
					UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Destruction Check 1 failed"));
				}
				

				if (!Inventory->DeleteItemFromInventory(Rule->Inputs[i]->GameItem))
				{
					UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Attempting to add %s to ObjectsToDestroy"), *Rule->Inputs[i]->Name);
					if (Rule->Inputs[i]->GameItem)
					{
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: %s should be added to ObjectsToDestroy"), *Rule->Inputs[i]->Name);
						ObjectsToDestroy.Add(Rule->Inputs[i]->GameItem->GetOwner());
						ItemsToDestroy.Add(Rule->Inputs[i]->GameItem);
						UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: GetOwner is valid"));
					}
					else
					{
						UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: !Rule->Inputs[i]->GameItem")); //fault is here
					}
				}
				else
				{
					UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Destruction check 2 failed"));
				}
			}
		}
		else 
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Destruction sequence failed for %s"), *Rule->Inputs[i]->Name);
		} 
	
	}


	//Rule->ToOutputsPtr();
	//Rule->GetDbItems();
	int32 SpawnIndex = 0;
	bool FirstOutput = true;
	
	for (UTerm* Output : Rule->Outputs)
	{
		UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Rule %s has %d outputs1"), *Rule->Action, Rule->Outputs.Num());
		bool Found = false;
		UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Found is false 1"));
		for (UTerm* Input : Rule->Inputs)
		{
			if (Output->Name == TEXT("Player"))
			{
				UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Output->Name == player"));
				for (UItemProperty* OutputProperty : Output->Properties)
				{
					UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: PlayerProperties being updated"));
					APuzzleManager::GetInstance()->UpdatePlayerProperties(OutputProperty);
				}
			}
			if (Output->Name == Input->Name)
			{
				UE_LOG(LogTemp, Error, TEXT("EXECUTERULE: Output->Name == Input->Name"));
				Found = true;
				for (UItemProperty* OutputProperty : Output->Properties)
				{
					if (OutputProperty) UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: OutputProperty is valid %s"), *OutputProperty->Value);
					if (!OutputProperty) continue;
					if (Input && Input->GameItem)
					{
						UItemProperty* Property = Input->GameItem->GetProperty(OutputProperty->Name);
						if (Property != nullptr && Property->Name != TEXT("Contains"))
						{
							Property->Value = OutputProperty->Value;
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Property to change: %s"), *Property->Name);
							break;
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Adding OutputProperty %s %s"), *OutputProperty->Name, *OutputProperty->Value);
							Input->GameItem->Properties.Add(OutputProperty);
						}
					}
					
				}
			}

			if (Output && Output->GameItem && Output->GameItem->GetOwner())
			{
				if (Output->HasProperty(PMInstance->DeadProp))
				{
					ObjectsToDestroy.Add(Output->GameItem->GetOwner());
					ItemsToDestroy.Add(Output->GameItem);
				}
			}
			


			if (Output->HasProperty(PMInstance->InfoProp))
			{
				PropForInfo->Name = "has";
				PropForInfo->Value = Output->DbItem->Name;

				UGameItem* Player = PMInstance->GetPlayer();
				UItem* PlayerDb = Player->DbItem;
				if (PropForInfo) PlayerDb->AddProperty(PropForInfo);
			}

			
		}
		if (!Found)
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Found = false2"));
			if (Output->DbItem->ItemPrefab != nullptr)
			{
				UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: DbItem %s for Output is valid"), *Output->DbItem->Name);
				//Output DbItem needs to be initialised
    			//SpawnParams.Owner = ItemGO;
    			//SpawnParams.Instigator = ItemGO->GetInstigator();
				AActor* ItemGO = nullptr;
				UGameItem* GameItem = nullptr;
				if (ItemGO)
				{
						GameItem = NewObject<UGameItem>(ItemGO, UGameItem::StaticClass());
						if (GameItem)
						{
							UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GameItem created"));
							GameItem->RegisterComponent();
						}
				}

				if (ObjectsToDestroy.Num() > SpawnIndex)
				{
					UE_LOG(LogTemp, Display, TEXT("ObjectsToDestroy.Num() > SpawnIndex"));

					if (ObjectsToDestroy.IsValidIndex(SpawnIndex) && ObjectsToDestroy[SpawnIndex])
					{
						FTransform Transform = ObjectsToDestroy[SpawnIndex]->GetTransform();
						FCollisionQueryParams QueryParams;
						QueryParams.AddIgnoredActor(ObjectsToDestroy[SpawnIndex]);
						//QueryParams.AddIgnoredActor(PMInstance->Player);

						UGameItem* ObjectGI = ObjectsToDestroy[SpawnIndex]->FindComponentByClass<UGameItem>();

						if (ObjectGI && ObjectGI->InInventory)
						{
							UE_LOG(LogTemp, Display, TEXT("ObjectGI is %s"), *ObjectGI->Name);
							if (ObjectsToKeep.IsValidIndex(SpawnIndex) && ObjectsToKeep[SpawnIndex])
							{
								UE_LOG(LogTemp, Display, TEXT("Getting spawn from player"));
								Transform = PMInstance->Player->GetTransform();
								FVector ObjectLocation = Transform.GetLocation();
								ObjectLocation.X = ObjectLocation.X + 20.0f;
								Transform.SetLocation(ObjectLocation);
							}
							else if (PMInstance->Player)
							{
								UE_LOG(LogTemp, Display, TEXT("Getting spawn from player"));
								Transform = PMInstance->Player->GetTransform();
								FVector ObjectLocation = Transform.GetLocation();
								ObjectLocation.X = ObjectLocation.X + 20.0f;
								Transform.SetLocation(ObjectLocation);
							}
							else
							{
								UE_LOG(LogTemp, Display, TEXT("Fucked spawning lol"));
							}
						}
						else if (ObjectGI && ObjectsToKeep.Num() == 0)
						{
							UE_LOG(LogTemp, Display, TEXT("Getting spawn from player"));
							Transform = PMInstance->Player->GetTransform();
							FVector ObjectLocation = Transform.GetLocation();
							ObjectLocation.X = ObjectLocation.X + 20.0f;
							Transform.SetLocation(ObjectLocation);
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("ObjectGI is not in inventory"));
						}

						FVector SpawnLocation = Transform.GetLocation();
						FRotator SpawnRotation = Transform.GetRotation().Rotator();


						FCollisionShape Box = FCollisionShape::MakeBox(FVector(50.0f, 50.0f, 50.0f));
						TArray<FOverlapResult> OverlapResults;
						bool bOverlap = World->OverlapMultiByChannel(OverlapResults, SpawnLocation, FQuat::Identity, ECC_WorldStatic, Box, QueryParams);

						if (bOverlap)
						{
							FVector Direction = FVector::ZeroVector;
							for (const FOverlapResult& Result : OverlapResults)
							{
								if (Result.GetActor())
								{
									FVector ColliderLocation = Result.GetActor()->GetActorLocation();
									Direction += (SpawnLocation - ColliderLocation).GetSafeNormal();
								}
							}
							Direction /= OverlapResults.Num(); 

							FVector AdjustedLocation = SpawnLocation + Direction * 10.0f; 
							Transform.SetLocation(AdjustedLocation);
							UE_LOG(LogTemp, Display, TEXT("Item position adjusted to avoid collision"));
						}

						FActorSpawnParameters SpawnParams;
						if (Output->DbItem->ItemPrefab && World && Output->DbItem->Name != TEXT("Player") && PMInstance && PMInstance->Player)
						{
							FTransform PlayerTransform = PMInstance->Player->GetTransform();
							ItemGO = World->SpawnActor<AActor>(Output->DbItem->ItemPrefab.Get(), Transform, SpawnParams);
							FVector PlayerLocation = PlayerTransform.GetLocation();
							PlayerLocation.Z = 40.0f;
							PlayerTransform.SetLocation(PlayerLocation);
						
							UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: 1Output %s has been spawned"), *Output->Name);
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("OUTPUT HAS NOT BEEN SPAWNED"));
						}
					}
					else
					{
						UE_LOG(LogTemp, Display, TEXT("ObjectsToDestroy[SpawnIndex] is null/not valid index"));
					}
					
				}
				else if (ObjectsToDestroy.Num() == 0)//need to implement logic for rules with one input and two outputs where the input is not destroyed, for now rules 45, 54 and 55 will be removed/edited, rule 87 edited too
				{	 																		 //may also need logic for 1 input 2 outputs where input is destroyed
					FTransform Transform = Rule->Inputs[0]->GameItem->GetOwner()->GetTransform();
					FVector SpawnLocation = Transform.GetLocation();
					FRotator SpawnRotation = Transform.GetRotation().Rotator();
					UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: OTD == 0"));

					if (HitGameItem && HeldItem)
					{
						if (HitGameItem->InInventory && HeldItem->InInventory && PMInstance->Player)
						{
							UE_LOG(LogTemp, Display, TEXT("Items InInventory, Getting spawn from player"));
							Transform = PMInstance->Player->GetTransform();
							FVector ObjectLocation = Transform.GetLocation();
							ObjectLocation.X = ObjectLocation.X + 20.0f;
							Transform.SetLocation(ObjectLocation);
							SpawnLocation = Transform.GetLocation();
							SpawnRotation = Transform.GetRotation().Rotator();
						}
						else
						{
							UE_LOG(LogTemp, Display, TEXT("Items not InInventory"));
						}
					}
					else if (HitGameItem)
					{
						if (HitGameItem->InInventory)
						{
							UE_LOG(LogTemp, Display, TEXT("HitGameItem InInventory, Getting spawn from player"));
							Transform = PMInstance->Player->GetTransform();
							FVector ObjectLocation = Transform.GetLocation();
							ObjectLocation.X = ObjectLocation.X + 20.0f;
							Transform.SetLocation(ObjectLocation);
							SpawnLocation = Transform.GetLocation();
							SpawnRotation = Transform.GetRotation().Rotator();
						}
					}
					else if (HeldItem)
					{
						if (HeldItem->InInventory)
						{
							UE_LOG(LogTemp, Display, TEXT("HeldItem InInventory, Getting spawn from player"));
							Transform = PMInstance->Player->GetTransform();
							FVector ObjectLocation = Transform.GetLocation();
							ObjectLocation.X = ObjectLocation.X + 20.0f;
							Transform.SetLocation(ObjectLocation);
							SpawnLocation = Transform.GetLocation();
							SpawnRotation = Transform.GetRotation().Rotator();
						}
					}
					
					FCollisionQueryParams QueryParams;
					QueryParams.AddIgnoredActor(Rule->Inputs[0]->GameItem->GetOwner());
					QueryParams.AddIgnoredActor(PMInstance->Player);

					FCollisionShape Box = FCollisionShape::MakeBox(FVector(50.0f, 50.0f, 50.0f)); 
					TArray<FOverlapResult> OverlapResults;
					bool bOverlap = World->OverlapMultiByChannel(OverlapResults, SpawnLocation, FQuat::Identity, ECC_WorldStatic, Box, QueryParams);

					if (bOverlap)
					{
						FVector Direction = FVector::ZeroVector;
						for (const FOverlapResult& Result : OverlapResults)
						{
							if (Result.GetActor())
							{
								FVector ColliderLocation = Result.GetActor()->GetActorLocation();
								Direction += (SpawnLocation - ColliderLocation).GetSafeNormal();
							}
						}
						Direction /= OverlapResults.Num(); 

						FVector AdjustedLocation = SpawnLocation + Direction * 50.0f; 
						Transform.SetLocation(AdjustedLocation);
						UE_LOG(LogTemp, Display, TEXT("Item position adjusted to avoid collision"));
					}

					FActorSpawnParameters SpawnParams;

					if (Output->DbItem->ItemPrefab && World && Output->DbItem->Name != TEXT("Player") && PMInstance && PMInstance->Player)
					{
						FTransform PlayerTransform = PMInstance->Player->GetTransform();
						ItemGO = World->SpawnActor<AActor>(Output->DbItem->ItemPrefab.Get(), Transform, SpawnParams);
						FVector PlayerLocation = PlayerTransform.GetLocation();
						PlayerLocation.Z = 41.0f;
						PMInstance->Player->SetActorLocation(PlayerLocation);

						UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: 2Output %s has been spawned"), *Output->Name);
					}
					else
					{
						UE_LOG(LogTemp, Display, TEXT("OUTPUT HAS NOT BEEN SPAWNED"));
					}
				}
				//GameItem->Setup(Output->DbItem->Name, Output->DbItem); need to have 

				if (Rule->bInventory)
				{
					if (GameItem->Name == Rule->Outputs[0]->Name || FirstOutput)
					{
						Inventory->AddItemToInventory(GameItem);
					}
				} 
				
			}
			else
			{
				UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Output DbItem is null"));
			}
		}
		FirstOutput = false;
	}

	//added from below
	UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: ObjectsToDestroy has %d actors"), ObjectsToDestroy.Num());
	/* for (AActor* GO : ObjectsToDestroy)
	{
		UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Trying to destroy actor"));
		if (GO)
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Trying to destroy actor, actor is valid"));
			GO->Destroy();
		}
		else
		{
			UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: GO in ActorsToDestroy is not valid"));
		}
	}
 */
	UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: ItemsToDestroy has %d items"), ItemsToDestroy.Num());
	TArray<TPair<UItem*, URule*>> ItemsToRespawn;
	for (UGameItem* GI : ItemsToDestroy)
	{
    	if (!GI || !IsValid(GI)) continue;
    	if (PMInstance->SPHINX3Mode && RespawnItem(GI, Rule, PMInstance))
    	{
        	ItemsToRespawn.Add(TPair<UItem*, URule*>(GI->DbItem, Rule));
    	}
	}

	for (AActor* GO : ObjectsToDestroy)
	{
    	if (GO) GO->Destroy();
	}


	AGenerator* Gen = AGenerator::GetInstance();
	for (TPair<UItem*, URule*>& Pair : ItemsToRespawn)
	{
    	if (Gen && IsValid(Pair.Key))
    	{
        	Gen->Spawn(World, Pair.Key, nullptr, nullptr, true);
    	}
	}
	
//added from below
	//UE_LOG(LogTemp, Display, TEXT("EXECUTERULE: Prior to PM, ER Input[0]->GameItem is %s, and R Input[0]->GameItem is %s"), *ExecutableRule->Inputs[0]->GameItem->Name, *Rule->Inputs[0]->GameItem->Name);

	PMInstance->ExecuteRule(ExecutableRule, ItemsToDestroy);
	/* UE_LOG(LogTemp, Warning, TEXT("EXECUTERULE: ObjectsToDestroy has %d actors"), ObjectsToDestroy.Num());
	for (AActor* GO : ObjectsToDestroy)
	{
		UE_LOG(LogTemp, Display, TEXT("Trying to destroy actor"));
		if (GO)
		{
			UE_LOG(LogTemp, Display, TEXT("Trying to destroy actor, actor is valid"));
			GO->Destroy();
		}
	} */	
}

bool UGameItem::RespawnItem(UGameItem* GameItem, URule* Rule, APuzzleManager* PMInstance)
{
	UE_LOG(LogTemp, Display, TEXT("RESPAWNITEM: Called for %s"), *GameItem->Name);
	TArray<URule*> ActiveRules;
	bool ToBeRespawned = false;
	for (TPair<UPuzzlePoint*, FRulesStruct>& Pair : PMInstance->Leaves)
	{
		FRulesStruct* FoundLeavesRules = &Pair.Value;
        UPuzzlePoint* PP = Pair.Key;
        if (FoundLeavesRules)
        {
            if (FoundLeavesRules->RulesArray.Num() > 0)
            {
                for (URule* NewRule: FoundLeavesRules->RulesArray) 
                {
                    if (IsValid(NewRule) && NewRule && NewRule->Inputs.Num() > 0) //excludes rule that was just executed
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
	/* for (URule* AR : ActiveRules)
	{
		if (AR->ContainsOutputRespawn(GameItem))
		{
			IsOutput = true;
			break;
		}
	} */
	
	if (IsInput /* && !IsOutput */)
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

bool UGameItem::RuleFulfilled(URule* Rule)
{
	//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: RuleFulfilled called for %s"), *Rule->ToString());
	AInventoryManager* InventoryManager = AInventoryManager::GetInstance();
	APuzzleManager* PMInstance = APuzzleManager::GetInstance();
	UGameItem* Player = PMInstance->GetPlayer();
    
    if (!Rule) 
    {
		//UE_LOG(LogTemp, Display, TEXT("No rule in rule fulfilled"));
        return false;
    }
 
    if (Rule->Inputs.Num() == 0) 
    {
		//UE_LOG(LogTemp, Display, TEXT("Rule in RuleFulfilled is valid but has no inputs"));
        return false;
    }

	for (UTerm* Input : Rule->Inputs)
	{
		Input->ToPropPtrs();
	}

	if (PMInstance->SPHINX3Mode)
	{
		bool RuleHasPlayer = false;
		bool PlayerHasInfoProp = false;
		for (UTerm* Input : Rule->Inputs)
		{
			if (Input && Input->Name =="Player")
			{
				RuleHasPlayer = true;
				for (UItemProperty* Prop : Input->Properties)
				{	
					if (Prop && Prop->Value.Contains(TEXT("Info")))
					{
						//UE_LOG(LogTemp, Display, TEXT("Prop of rule has player and info"));
						for (UItemProperty* PlayerProp : Player->Properties)
						{
							if (PlayerProp->Name == Prop->Name && PlayerProp->Value == Prop->Value)
							{
								PlayerHasInfoProp = true;
							}
						}
					}		
				}
			}
		}

		if (RuleHasPlayer && !PlayerHasInfoProp)
		{
			return false;
		}
	}

    UGameItem* SelectedItem = InventoryManager->GetSelectedItem(); //gets held gameitem
	UGameItem* HitGameItem = InventoryManager->HitGameItem; //gets item hit by geosweep

	if (!HitGameItem)
	{
		//UE_LOG(LogTemp, Display, TEXT("HitGameItem is not valid for some fucking reason"));
	}

	if (HitGameItem && HitGameItem->IsInitNPC)
	{
		//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItem is InitNPC"));
		if (HitGameItem->GetOwner())
		{
			//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItem owner is valid"));
			AInitNPC* InitNPC = Cast<AInitNPC>(HitGameItem->GetOwner());
			if (InitNPC)
			{
				//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: Goal of hit NPC is %s"), *InitNPC->OwningPP->MainGoal->ToString());
			}
		}
		else
		{
			//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItemOwner is not valid"));
		}
	}
	else
	{
		//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HeldItem is not valid"));
	}
	if (HitGameItem && !SelectedItem && Rule->Inputs.Num() == 1) //if item hit by geosweep is valid and player is not holding item
	{
		bool ClickedItemFulfilled = true;
		//UE_LOG(LogTemp, Display, TEXT("HitGameItem is %s"), *HitGameItem->Name);
		for (UTerm* Input : Rule->Inputs)
    	{
			if (HitGameItem->FulfillsProperties(Input))
			{
				//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItem %s fulfills properties of rule %s"), *HitGameItem->Name, *Rule->ToString());
			}
			//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItem is %s and Input is %s"), *HitGameItem->Name, *Input->Name);
        	if (HitGameItem) /* && (HitGameItem->Name == Input->Name || HitGameItem->DbItem->GetSuperTypes().Contains(Input->Name)) */
        	{
				//UE_LOG(LogTemp, Display, TEXT("HitGameItem check 1 succeeded"));
            	if (!HitGameItem->FulfillsProperties(Input))
            	{
                	ClickedItemFulfilled = false;
					//UE_LOG(LogTemp, Display, TEXT("HitGameItem check 2 succeeded"));
                	break;
            	}
				else
				{
					//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItem check 2 failed"));
				}
        	}
			else
			{
				//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: HitGameItem check 1 failed"));
				ClickedItemFulfilled = false;
				break;
			}
    	}
		if (ClickedItemFulfilled)
		{
			//UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: RULE %s IS FULFILLED BY %s"), *Rule->GetRuleAsString(), *HitGameItem->Name);
			return true;
		}
	}


	//if Rule contains Player, query Player properties


	if (SelectedItem && HitGameItem) //if player is holding item and has hit a game item in the world
	{
		bool SelectedItemFulfilled = false;
    	bool ClickedItemFulfilled = false;
		SelectedItem->DbItem->ToPropPtrs();

    	for (UTerm* Input : Rule->Inputs)
    	{
        	if (SelectedItem) //&& (SelectedItem->Name == Input->Name || SelectedItem->DbItem->GetSuperTypes().Contains(Input->Name)))
        	{
            	if (SelectedItem->FulfillsProperties(Input))
            	{
                	SelectedItemFulfilled = true;
                	break;
            	}
        	}
    	}

		if (HitGameItem->IsInitNPC)
		{
			AInitNPC* InitNPC = Cast<AInitNPC>(HitGameItem->GetOwner());
			if (InitNPC && InitNPC->OwningPP && InitNPC->OwningPP->MainGoal)
			{
				for (UTerm* Input : Rule->Inputs)
    			{
					UGameItem* InitNPCGameItem = InitNPC->FindComponentByClass<UGameItem>();
                	if (InitNPCGameItem && InitNPCGameItem->FulfillsProperties(Input))
                	{
                    	ClickedItemFulfilled = true;
                 		break;
                	}			
    			}
			}
			
		}
		else
		{
			for (UTerm* Input : Rule->Inputs)
    		{

        		if (HitGameItem) //&& (HitGameItem->Name == Input->Name || HitGameItem->DbItem->GetSuperTypes().Contains(Input->Name)))
        		{
            		if (HitGameItem->FulfillsProperties(Input))
            		{
                		ClickedItemFulfilled = true;
                		break;
            		}
        		}
    		}
		}
    	

		if (SelectedItemFulfilled && ClickedItemFulfilled)
		{
			UE_LOG(LogTemp, Display, TEXT("RULEFULFILLED: RULE %s IS FULFILLED BY %s"), *Rule->GetRuleAsString(), *HitGameItem->Name);
		}

    	return SelectedItemFulfilled && ClickedItemFulfilled;
	}

   return false;
}

bool UGameItem::FulfillsProperties(UTerm* Input)
{
	for (UItemProperty* Property : Input->Properties)
	{
		if (Property)
		{
			UE_LOG(LogTemp, Display, TEXT("FulfillsProperties for %s: %s has property %s %s"), *Name, *Input->Name, *Property->Name, *Property->Value);
			if(!HasProperty(Property))
			{
				UE_LOG(LogTemp, Display, TEXT("%s does not have %s %s as a property"), *Name, *Property->Name, *Property->Value);
				return false;
			}
		}
		
	}
	return true;
}

bool UGameItem::HasProperty(UItemProperty* PropertyToCheck)
{
	if (!PropertyToCheck) return false;
	if (!DbItem) return false;
	//if (PropertyToCheck) UE_LOG(LogTemp, Display, TEXT("HasProperty called for %s %s"), *PropertyToCheck->Name, *PropertyToCheck->Value);

	for (UItemProperty* Property : Properties)
	{
		if (Property)
		{
			if (Property->Equals(PropertyToCheck))
			{
				return true;
			}
		}
	}

	if (IsInitNPC)
	{
		for (UItemProperty* Prop : Properties)
		{
			if (Prop)
			{
				if (Prop->Equals(PropertyToCheck))
				{
					return true;
				}
			}
		}
	}

	return false;
}

UItemProperty* UGameItem::GetProperty(FString PropertyName)
{
	if (DbItem->Properties.Num() > 0)
	{
		for (UItemProperty* Property : DbItem->Properties)
		{
			if (Property)
			{
				if (Property->Name == PropertyName)
				{
					return Property;
				}
			}
			
		}
	}
	
	UE_LOG(LogTemp, Display, TEXT("GETPROPERTY: Could not get property for %s"), *PropertyName);
	return nullptr;
}

bool UGameItem::IsDestructible()
{
	UItemProperty* Destructible = GetProperty(TEXT("Indestructible"));
	if (Destructible != nullptr)
	{
		if(Destructible->Value == TEXT("True"))
		{
			return false;
		}
	}
	return true;
}

//void UGameItem::Inspect() //needs Player.h

FString UGameItem::ToString()
{
	return Name;
}



/* void UGameItem::OnGameItemClicked(AActor* ActionMenu, AActor* ButtonPrefab, UTextBlock* ActionHeader, UPuzzlePoint* PP, bool Inventory)
{
	if (!Inventory)
	{
		OnGameItemClicked(ActionMenu, ButtonPrefab, ActionHeader, PP);
	}
	else
	{
		if (Selected)
		{
			OnGameItemClicked(ActionMenu, ButtonPrefab, ActionHeader, PP);
		}
		else
		{
			UWidgetComponent* WidgetComp = NewObject<UWidgetComponent>(ActionMenu, UWidgetComponent::StaticClass());
            if (WidgetComp)
            {
            	WidgetComp->SetupAttachment(ActionMenu->GetRootComponent());
                WidgetComp->SetWidgetClass(UActionBtn::StaticClass());
                WidgetComp->SetDrawSize(FVector2D(200, 100)); 
                WidgetComp->RegisterComponent();
                
                UActionBtn* ButtonWidget = Cast<UActionBtn>(WidgetComp->GetUserWidgetObject());
                if (ButtonWidget)
                {
                    URule* Rule = NewObject<URule>(this, URule::StaticClass());
                    Rule->Action = TEXT("Select");
                    ButtonWidget->InitializeButton(this, Rule);
                }
            }

			OnGameItemClicked(ActionMenu, ButtonPrefab, ActionHeader, PP);
		}
		
	}

} */


/* void UGameItem::OnGameItemMouseOver(UTextBlock* UITextRef)
{
    if (Name != "Player" && DbItem != nullptr && UITextRef != nullptr)
    {
        UITextRef->SetText(FText::FromString(DbItem->Description));
    }
} */

//from RuleFulfilled()
/* if (Rule != nullptr)
	{
		Rule->Inputs[0]->GameItem = this;
		UE_LOG(LogTemp, Display, TEXT("Rule->Inputs[0]->GameItem is %s"), *Rule->Inputs[0]->GameItem->Name);
		if (!this->FulfillsProperties(Rule->Inputs[0]))
		{
			return false;
		}

		if (Rule->Inputs.Num() > 1)
		{
			UE_LOG(LogTemp, Error, TEXT("Rule inputs > 1, %d"), Rule->Inputs.Num());
			int i = 1;
			if (Rule)
			{
				UGameItem* SelectedItem = InventoryManager->GetSelectedItem();
				UE_LOG(LogTemp, Display, TEXT("GetSelectedItem called"));
				if (SelectedItem != nullptr)
				{
					UE_LOG(LogTemp, Warning, TEXT("SelectedItem is %s"), *SelectedItem->Name);
					
					if (SelectedItem->Name == Rule->Inputs[1]->Name || SelectedItem->DbItem->GetSuperTypes().Contains(Rule->Inputs[1]->Name))
					{
						UE_LOG(LogTemp, Display, TEXT("SelectedItem == Input 1"));
						if (SelectedItem->FulfillsProperties(Rule->Inputs[1]))
						{
							UE_LOG(LogTemp, Display, TEXT("SelectedItem does fulfill properties"));
							Rule->Inputs[1]->GameItem = SelectedItem;
							i = 2;
						}
					}
					else
					{
						UE_LOG(LogTemp, Display, TEXT("Fulfill properties is false"));
						return false;
					}
				}
				else 
				{
					return false;
				}
			}
			TArray<UGameItem*> Inventory = InventoryManager->GetInventory();

			if (Inventory.Num() == 0 && !Rule->HasPlayerInput())
			{
				UE_LOG(LogTemp, Display, TEXT("Rule does not have player input and inventory is 0"));
				//return false;
			}
			for (; i < Rule->Inputs.Num(); i++)
			{
				bool Found = false;
				if (Rule->Inputs[i]->Name == TEXT("Player"))
				{
					if (APuzzleManager::GetInstance()->GetPlayer()->FulfillsProperties(Rule->Inputs[1]))
					{
						Found = true;
						Rule->Inputs[i]->GameItem = APuzzleManager::GetInstance()->GetPlayer();
					}
				}
				for (UGameItem* InventoryItem : Inventory)
				{
					if (InventoryItem->Name == Rule->Inputs[i]->Name || InventoryItem->DbItem->GetSuperTypes().Contains(Rule->Inputs[i]->Name))
					{
						if(InventoryItem->FulfillsProperties(Rule->Inputs[i]))
						{
							Found = true;
							Rule->Inputs[i]->GameItem = InventoryItem;
						}
					}
				}
				if (!Found)
				{
					return false;
				}
			}
		}
		UE_LOG(LogTemp, Display, TEXT("Returning TRUE"));
		return true;
	}
	return false; */