// Fill out your copyright notice in the Description page of Project Settings.


#include "PCG/Terrain/CustomSplineArea.h"

// Sets default values
ACustomSplineArea::ACustomSplineArea()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void ACustomSplineArea::BeginPlay()
{
	Super::BeginPlay();
	
}

void ACustomSplineArea::SetPossibleEntrance()
{
}

// Called every frame
void ACustomSplineArea::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

