// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Area.h"
#include "Rule.h"
#include "Item.h"
#include "Term.h"
#include "GameItem.h"
#include "GameArea.h"
#include "VectorStruct.h"
#include "PuzzleManager.h"
#include "InventoryManager.h"
#include "PuzzlePoint.h"
#include "GamePuzzlePoint.h"
#include "Generator.generated.h"

class ASpawnPoint;

//Make singleton, see GenerateForArea in PuzzleManager

UCLASS()
class SPHINX_DEV_API AGenerator : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AGenerator();

	static AGenerator* GetInstance();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	static const bool DebugMode = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FindSpawnDelay = 5.0f;

	UPROPERTY()
	float SpawnAttempts = 0.0f;

	UPROPERTY()
	float MaxSpawnAttempts = 50.0f;

	void Spawn(UWorld* World, UItem* Item, URule* Rule, UPuzzlePoint* PP, bool ExactItem);

	URule* GeneratePuzzleStartingFrom(UPuzzlePoint* PP, TArray<UPuzzlePoint*> NewAccessiblePPs, int depth);

	bool GenerateInputs(UTerm* StartTerm, URule* ParentRule, int32 Depth, UPuzzlePoint* CurrentPP, TArray<UPuzzlePoint*> NewAccessiblePPs, TArray<UItem*> ItemsInLevel, TWeakObjectPtr<AGenerator> GInstance, UTerm* GoalTerm);
	
	AGamePuzzlePoint* FindGamePuzzlePoint(UPuzzlePoint* PP);

	void GetAllAttachedActors(AActor* ParentActor, TArray<AActor*>& OutActors);

	UWorld* GetWorldForGenerator();

	ASpawnPoint* GetSpawnPointFor(UItem* Item);

	TArray<ASpawnPoint*> GetAllSpawnPoints();

	TArray<ASpawnPoint*> GetSPsInViewport();

	UTerm* ChooseGoal(UPuzzlePoint* PP);

	bool MannWhitney(const TArray<double>& Arc, const TArray<double>& Puzzle);

	UFUNCTION()
	bool CheckIfValidSpawnPoint(UItem* Item);

	UFUNCTION()
	bool ValidatePuzzle(UPuzzlePoint* CurrentPP);

	UFUNCTION()
	UItem* GetItemForSupertype(UItem* SuperItem);

	UFUNCTION()
	TArray<double> GetPuzzleArc(UPuzzlePoint* CurrentPP);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool SPHINX3Mode = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	bool BadPuzzlesMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool LowAlphaMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool SuperLowAlphaMode = false;

	UPROPERTY()
	TArray<UItem*> SpawnList;
	

	int32 GetCriticalValue(int32 A, int32 B);

	TArray<FString> SpawnedItems;

	UFUNCTION()
	void RetryGetSpawnPointFor(UItem* Item);

	int MAX_DEPTH = 20;

	int MaxGoalDepth = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int MaxDepth = 10; //for debug

	UPROPERTY()
	APuzzleManager* PMInstance;

	UPROPERTY()
	AInventoryManager* InventoryInstance;

	UPROPERTY()
	TArray<FString> GenPickedGoalStrings;

	UPROPERTY()
	TArray<UTerm*> GenPickedGoals;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int MinComplexity = 2;

	//expressive range debug mode
	bool GenerateInputsDebug(UTerm* StartTerm, URule* ParentRule, int32 Depth, TWeakObjectPtr<AGenerator> GInstance, UTerm* GoalTerm);
	
	URule* GeneratePuzzleStartingFromDebug(UTerm* DebugGoal, int depth);

	void CalculateMaxPuzzles();

	int SuccessfulPuzzles = 0;
	
	UPROPERTY()
	TArray<FString> SuccessfulPuzzleStrings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TSubclassOf<UTerm>> PuzzleGoalsDebug;

	UPROPERTY()
	TArray<UTerm*> DebugPtrs;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arcs")
	TArray<double> Arc0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arcs")
	TArray<double> Arc1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Arcs")
	TArray<double> Arc2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Arcs")
	TArray<double> PuzzleArc;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
  

	static TWeakObjectPtr<AGenerator> Instance;

	//static TMap<UArea*, URule*> PuzzlesPerArea;


	UPROPERTY(EditAnywhere)
	TArray<UGameItem*> StartingInventory;

	static FString PuzzleString;

	static FString DebugPuzzleString;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
