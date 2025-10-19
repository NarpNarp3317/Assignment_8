// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StageNode.generated.h"

/*
 *  use stage like a node to link and make stream
 */

UENUM(BlueprintType)
enum class EStageStreamType : uint8
{
	None UMETA(DisplayName = "None"),//none
	MainPath UMETA(DisplayName = "MainPath"),// one of main path
	SideBranch UMETA(DisplayName = "Branch"),
// sidebranch from the main path. to prevent player to movearound the completed map again, shorten the branch and reduce possible fatigue
	Insertable UMETA(DisplayName = "Insertable") // small branch that can be inserted on any branch--> only once branching(?)
};



USTRUCT(BlueprintType)
struct FStageNode
{
	GENERATED_BODY()
	
	UPROPERTY()
	FName StageID;
	UPROPERTY()
	FVector2D Position;
	UPROPERTY()
	TArray<FName> ConnectedStages;
	UPROPERTY()
	bool bHasExplored;// did player visited here? --> this could be change when the map them changes with event, or the stage ? can be revealed by certain items
	
UPROPERTY()
	EStageStreamType StreamType;

	



};