// Fill out your copyright notice in the Description page of Project Settings.


#include "Rule.h"
#include "Item.h"
#include "PuzzleManager.h"

URule::URule()
{
/*     UTerm* InputTerm  = NewObject<UTerm>(this, UTerm::StaticClass(), TEXT("InputTermInstance"));
    if (InputTerm)
    {
        InputTerm->Description = TEXT("Input");
        Inputs.Add(InputTerm);
    }
   
   
    UTerm* OutputTerm  = NewObject<UTerm>(this, UTerm::StaticClass(), TEXT("OutputTermInstance"));
    if (OutputTerm)
    {
        OutputTerm->Description = TEXT("Output"); //could be Name rather than Description
        Outputs.Add(OutputTerm);
    }  */

    //this->ToInputsPtr();
    //this->ToOutputsPtr();
    //this->ToChildrenPtr();
    
}

URule::URule(const FString& Action)
{
    this->Action = Action;
}

bool URule::IsEqual(const UObject* OtherObject) const
{
    const URule* OtherRule = Cast<URule>(OtherObject);
    if (OtherRule != nullptr)
    {
        return OtherRule->Name.Equals(Name);
    }
    return false;
}

void URule::AddOutput()
{
    UTerm* OutputTerm  = NewObject<UTerm>(this, UTerm::StaticClass(), TEXT("OutputTermInstance"));
    if (OutputTerm)
    {
        OutputTerm->Description = TEXT("Output");
        Outputs.Add(OutputTerm);
    } 
}

void URule::AddInput()
{
    UTerm* InputTerm  = NewObject<UTerm>(this, UTerm::StaticClass(), TEXT("InputTermInstance"));
    if (InputTerm)
    {
        InputTerm->Description = TEXT("Input");
        Inputs.Add(InputTerm);
    } 
}

void URule::DeleteOutputAtIndex(int32 Index)
{
    if (Outputs.IsValidIndex(Index))
    {
        Outputs.RemoveAt(Index);
    }
}

void URule::DeleteInputAtIndex(int32 Index)
{
    if (Inputs.IsValidIndex(Index))
    {
        Inputs.RemoveAt(Index);
    }
}

void URule::AddChildRule(URule* Child)
{
    if (Child != nullptr)
    {
        Children.Add(Child);
    }
}

void URule::RemoveLastAddedRule()
{
    if (Children.Num() > 0)
    {
        Children.RemoveAt(Children.Num() - 1);
    }
}

bool URule::MainOutputIs(UTerm* Term) const 
{
    //UE_LOG(LogTemp, Warning, TEXT("MainOutput is %s and Term is %s"), *Outputs[0]->GetTermAsString(), *Term->GetTermAsString());

    bool Found = false;

    Term->ToPropPtrs();
    Outputs[0]->ToPropPtrs();
    FString StartTermString = Term->GetTermAsString();
    FString OutputTermString = Outputs[0]->GetTermAsString();

    if (Term->Name == TEXT("Player"))
    {
        StartTermString = StartTermString.TrimEnd();
        StartTermString.RemoveAt(StartTermString.Len() - 1);
        FString InfoString = TEXT(", has:Information] ");
        StartTermString += InfoString;
    }

    if (StartTermString == OutputTermString)
    {
        UE_LOG(LogTemp, Display, TEXT("MAINOUTPUTIS: %s == %s, return true"), *StartTermString, *OutputTermString);
        return true;
    }
   /*  else
    {
        UE_LOG(LogTemp, Display, TEXT("MAINOUTPUTIS: %s != %s, return false"), *StartTermString, *OutputTermString);
    } */
   

    for (UItemProperty* TermProp : Term->Properties)
    {
        for (UItemProperty* OutputProp : Outputs[0]->Properties)
        {
            if (OutputProp && TermProp)
            {
                
            }
        }
    }

    return Found;

}

bool URule::ContainsOutputTerm(UTerm* Term)
{   
    bool Found = false;

    Term->ToPropPtrs();

    FString TermString = Term->GetTermAsString();

    for (UTerm* Output : Outputs)
    {
        Output->ToPropPtrs();
    }

    if (Outputs.Num() >= 1)
    {
        for (UTerm* Output : Outputs)
        {
            UE_LOG(LogTemp, Display, TEXT("CONTAINSOUTPUTTERM: Output of Rule is %s, StartTerm is %s"), *TermString, *Output->GetTermAsString());
            if (TermString == Output->GetTermAsString())
            {
                UE_LOG(LogTemp, Display, TEXT("CONTAINSOUTPUTTERM: Output of Rule is %s EQUALS StartTerm is %s"), *TermString, *Output->GetTermAsString());
                Found = true;
                break;
            }
        }
    }

    return Found;
}

bool URule::HasPlayerInput()
{
    for (UTerm* T : Inputs)
    {
        if (T->Name == TEXT("Player"))
        {
            return true;
        }
    }
    return false;
}

FString URule::GetRuleAsString()
{
    return GetRuleAsString(true);
}


FString URule::GetRuleAsString(bool Speech)
{
    FString RuleAsString;

    for (UTerm* Output : Outputs)
    {
        if (Output != nullptr && Output->Name == "Speech" && !Speech)
        {
            continue;
        }
    
    
        RuleAsString += Output->Name;
        if(Output != nullptr && Output->Properties.Num() > 0)
        {
            RuleAsString += TEXT("[");
            for (int32 i = 0; i< Output->Properties.Num() - 1; i++)
            {
                RuleAsString += Output->Properties[i]->Name + TEXT(":");
                RuleAsString += Output->Properties[i]->Value;
                if (i < Output->Properties.Num() - 1)
                {
                    RuleAsString += TEXT(",");
                }
            }
            RuleAsString += TEXT("]");
        }
        else RuleAsString += TEXT("");
    }

    RuleAsString += TEXT("-->") + Action + TEXT("");
    for (UTerm* Input : Inputs)
    {
        RuleAsString += Input->Name;
        if (Input != nullptr && Input->Properties.Num() > 0)
        {
            RuleAsString += TEXT("[");
            for (int32 i = 0; i< Input->Properties.Num() - 1; i++)
            {
                RuleAsString += Input->Properties[i]->Name + TEXT(":");
                RuleAsString += Input->Properties[i]->Value;
                if (i < Input->Properties.Num() - 1)
                {
                    RuleAsString += TEXT(",");
                }
            }
            RuleAsString += TEXT("]");
        }
        else RuleAsString += TEXT("");
    }
    return RuleAsString;
}

FString URule::ToString()
{
    return GetRuleAsString();
}

FString URule::ToShortString()
{
    return GetRuleAsString(false);
}

bool URule::ContainsItem(UItem* Item)
{
    FString ItemName = Item->Name;
    for (UTerm* T : Inputs)
    {
        if (T != nullptr && T->Name == ItemName)
        {
            return true;
        }
    }
    for (UTerm* T : Outputs)
    {
        if (T != nullptr && T->Name == ItemName)
        {
            return true;
        }
    }
    return false;
}

bool URule::ContainsInputRespawn(UGameItem* GameItem)
{
    UE_LOG(LogTemp, Display, TEXT("CONTAINSINPUTRESPAWN: Called for %s"), *GameItem->Name);
    FString ItemName = GameItem->Name;
    for (UTerm* T : Inputs)
    {
        if (T != nullptr && T->Name == ItemName)
        {
            UE_LOG(LogTemp, Display, TEXT("CONTAINSINPUTRESPAWN: True for %s"), *GameItem->Name);
            return true;
        }
    }
    return false;
}

bool URule::ContainsOutputRespawn(UGameItem* GameItem)
{
    UE_LOG(LogTemp, Display, TEXT("CONTAINSOUTPUTRESPAWN: Called for %s"), *GameItem->Name);
    FString ItemName = GameItem->Name;
    for (UTerm* T : Outputs)
    {
        if (T != nullptr && T->Name == ItemName)
        {
            UE_LOG(LogTemp, Display, TEXT("CONTAINSOUTPUTRESPAWN: True for %s"), *GameItem->Name);
            return true;
        }
    } 
    return false;
}

URule* URule::Clone()
{
    URule* ClonedRule = NewObject<URule>(GetOuter(), GetClass());

    ClonedRule->Outputs = this->Outputs;
    ClonedRule->Inputs = this->Inputs;
    ClonedRule->Action = this->Action;
    ClonedRule->Hint = this->Hint;
    ClonedRule->Parent = this->Parent;
    ClonedRule->Children = this->Children;
    ClonedRule->bAutomatic = this->bAutomatic;
    ClonedRule->bSelectedInput = this->bSelectedInput;
    ClonedRule->bInventory = this->bInventory;
    ClonedRule->RuleNumber = this->RuleNumber;
    ClonedRule->Name = this->Name;

    return ClonedRule;
}

void URule::ToOutputsPtr()
{
    Outputs.Empty();
    
    for (TSubclassOf<UTerm> AssetClass : OutputsBP)
    {
        if (AssetClass != nullptr)
        {
            UTerm* TermPtr = NewObject<UTerm>(this, AssetClass);
            if (TermPtr != nullptr)
            {
                Outputs.Add(TermPtr);
                //UE_LOG(LogTemp, Error, TEXT("%s added to rule outputptrs"), *TermPtr->Name);
            }
        }
    }
}

void URule::ToInputsPtr()
{
    Inputs.Empty();

    for (TSubclassOf<UTerm> AssetClass : InputsBP)
    {
        if (AssetClass != nullptr)
        {
            UTerm* TermPtr = NewObject<UTerm>(this, AssetClass);
            if (TermPtr != nullptr)
            {
                Inputs.Add(TermPtr);
            }
        }
    }
}

void URule::ToChildrenPtr()
{
    for (TSubclassOf<URule> AssetClass : ChildrenBP)
    {
        if (AssetClass != nullptr)
        {
            URule* RulePtr = NewObject<URule>(this, AssetClass);
            if (RulePtr != nullptr)
            {
                Children.Add(RulePtr);
            }
        }
    }
}

FString URule::ToPMString()
{
    FString RuleAsString;
    
    RuleAsString += TEXT("-->") + Action + TEXT("");
    for (UTerm* Input : Inputs)
    {
        if (Input)
        {
            RuleAsString += Input->Name;
            if (Input != nullptr && Input->Properties.Num() > 0)
            {
                RuleAsString += TEXT("[");
                for (int32 i = 0; i< Input->Properties.Num() - 1; i++)
                {
                    if (Input->Properties[i])
                    {
                        RuleAsString += Input->Properties[i]->Name + TEXT(":");
                        RuleAsString += Input->Properties[i]->Value;
                        if (i < Input->Properties.Num() - 1)
                        {
                            RuleAsString += TEXT(",");
                        }
                    }
                }
                RuleAsString += TEXT("]");
            }
            else RuleAsString += TEXT("");
        }
    }
    return RuleAsString;
}

void URule::GetDbItems()
{
    APuzzleManager* PMInstance = APuzzleManager::GetInstance();

    if (PMInstance)
    {
        for (UTerm* Input : Inputs)
        {
            if (Input)
            {
                UItem* DbItemMatch = PMInstance->GetObject(Input->Name);
                Input->DbItem = DbItemMatch;
                /* Input->GameItem = NewObject<UGameItem>(this, UGameItem::StaticClass());
                if (Input->GameItem)
                {
                    Input->GameItem->RegisterComponent();
                    UE_LOG(LogTemp, Display, TEXT("GETDBITEMS: GI is valid"));
                }
                Input->GameItem->Name = Input->Name; */

                if (Input->DbItem) 
                {
                    UE_LOG(LogTemp, Display, TEXT("ARCMATH1: DBITEM for %s IS %s"), *Input->Name, *Input->DbItem->Name);
                }
                else 
                {
                    UE_LOG(LogTemp, Display, TEXT("ARCMATH1: DBITEM for %s IS NOT VALID"), *Input->Name);
                }
                
                
            }
        }

        for (UTerm* Output : Outputs)
        {
            if (Output)
            {
                UItem* DbItemMatch = PMInstance->GetObject(Output->Name);
                Output->DbItem = DbItemMatch;
                /* Output->GameItem = NewObject<UGameItem>(this, UGameItem::StaticClass());
                if (Output->GameItem)
                {
                    Output->GameItem->RegisterComponent();
                    UE_LOG(LogTemp, Display, TEXT("GETDBITEMS: GI is valid"));
                }
                Output->GameItem->Name = Output->Name; */
            } 
        }
    }
}

void URule::InitialiseRule()
{
    ToInputsPtr();
    ToOutputsPtr();
    GetDbItems();
    CalcCosineSim();
}

double URule::CalcCosineSim()
{
    //for each input, add vector to InputsVector
    //for each prop of input, check if prop is in list of vector props, if true, add to InputsVector

    //for each output, add vector to OutputsVector
    //for each prop of output, check if prop is in list of vector props, if true, add to OutputsVector
    APuzzleManager* PMInstance = APuzzleManager::GetInstance();
    if (PMInstance->SPHINX3Mode == false) return Similarity;
    //if (PMInstance->SPHINX3Mode == false && PMInstance->BadPuzzlesMode == false) return Similarity;
    
    for (UTerm* Input : Inputs)
    { 
        if (Input && Input->DbItem)
        {
            Input->ToPropPtrs();
            InputsVector = InputsVector + Input->DbItem->TensionVector;
            for (UItemProperty* Prop : PMInstance->AllProps)
            {
                if (Prop)
                {
                    for (UItemProperty* TermProp : Input->Properties)
                    {
                        if (TermProp) 
                        {
                            if (TermProp->Name == Prop->Name && TermProp->Value == Prop->Value)
                            {
                                InputsVector = InputsVector + Prop->TensionVector;
                            }
                        }
                    }
                }
            }
        }
    }

    for (UTerm* Output : Outputs)
    {
        if (Output && Output->DbItem)
        {
            Output->ToPropPtrs();
            OutputsVector = OutputsVector + Output->DbItem->TensionVector;
            for (UItemProperty* Prop : PMInstance->AllProps)
            {
                if (Prop)
                {
                    for (UItemProperty* TermProp : Output->Properties)
                    {
                        if (TermProp) 
                        {
                            if (TermProp->Name == Prop->Name && TermProp->Value == Prop->Value)
                            {
                                OutputsVector = OutputsVector + Prop->TensionVector;
                            }
                        }
                    }
                }
            }
        }
    }

    Similarity = FVector6D::CosineSim(InputsVector, OutputsVector);

    UE_LOG(LogTemp, Display, TEXT("ARCMATH (RULE): Similarity for rule %s is %lf"), *GetRuleAsString(), Similarity);
    return Similarity;
}

/* bool URule::MainOutputIs(UTerm* Term) const 
{
    UE_LOG(LogTemp, Warning, TEXT("MainOutput is %s and Term is %s"), *Outputs[0]->GetTermAsString(), *Term->GetTermAsString());

    bool Found = false;

    Term->ToPropPtrs();
    Outputs[0]->ToPropPtrs();

    for (UItemProperty* TermProp : Term->Properties)
    {
        //UE_LOG(LogTemp, Display, TEXT("Outputs[0] has %d properties"), Outputs[0]->Properties.Num());
        
        for (UItemProperty* OutputProp : Outputs[0]->Properties)
        {
            if (OutputProp && TermProp)
            {
                if (Term->GetTermAsString() == Outputs[0]->GetTermAsString())
                {
                   //UE_LOG(LogTemp, Warning, TEXT("MainOutput (CHECK1) is %s and IT EQUALS Term is %s"), *Outputs[0]->GetTermAsString(), *Term->GetTermAsString());
                }
                //UE_LOG(LogTemp, Display, TEXT("OutputProp is %s %s and TermProp is %s %s"), *OutputProp->Name, *OutputProp->Value, *TermProp->Name, *TermProp->Value);
                if (Term->Name == Outputs[0]->Name && OutputProp->Name == TermProp->Name && OutputProp->Value == TermProp->Value)
                {
                    UE_LOG(LogTemp, Error, TEXT("MainOutput is RAW %s and Term is %s"),*Outputs[0]->GetTermAsString(), *Term->GetTermAsString());
                    if (Term->GetTermAsString() == Outputs[0]->GetTermAsString())
                    {
                        //UE_LOG(LogTemp, Warning, TEXT("MainOutput (CHECK2) is %s and IT EQUALS Term is %s"), *Outputs[0]->GetTermAsString(), *Term->GetTermAsString());
                    }
                    Found = true;
                    break;
                }
                else if (Term->DbItem->Name == Outputs[0]->Name && OutputProp->Name == TermProp->Name && OutputProp->Value == TermProp->Value)
                {
                    UE_LOG(LogTemp, Error, TEXT("MainOutput is DBITEM %s and Term is %s MainOutputIs: Found = true, OutputProp is %s %s and TermProp is %s %s"),*Outputs[0]->Name, *Term->Name, *OutputProp->Name, *OutputProp->Value, *TermProp->Name, *TermProp->Value);
                    Found = true;
                    break;
                }
                else
                {
                    //UE_LOG(LogTemp, Display, TEXT("MainOutputIs: Found = false"));
                    Found = false;
                    break;
                }
            }
            else
            {
                //UE_LOG(LogTemp, Display, TEXT("OutputProp and TermProp null for some reason"));
            }
        }
    }

    return Found;

} */