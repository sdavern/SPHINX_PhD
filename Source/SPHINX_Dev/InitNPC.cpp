// Fill out your copyright notice in the Description page of Project Settings.


#include "InitNPC.h"

// Sets default values
AInitNPC::AInitNPC()
{
	PrimaryActorTick.bCanEverTick = true;
	
	GameItem = CreateDefaultSubobject<UGameItem>(TEXT("GameItem"));
	//GameItem->RegisterComponent();
	
	//GameItem->Name = Name;
	

}

// Called when the game starts or when spawned
void AInitNPC::BeginPlay()
{
	Super::BeginPlay();
	GameItem->IsInitNPC = true;
	//GameItem->Name = Name;
	//UE_LOG(LogTemp, Display, TEXT("InitNPC GameItem is named: %s"), *GameItem->Name);
	
	
}

// Called every frame
void AInitNPC::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AInitNPC::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

