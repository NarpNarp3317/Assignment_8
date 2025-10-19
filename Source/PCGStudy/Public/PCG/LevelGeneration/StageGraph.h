// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PCG/LevelGeneration/StageNode.h"
#include "StageGraph.generated.h"

/*
 *  stage for stage node
 */

USTRUCT(BlueprintType)
struct FStageGraph
{
	GENERATED_BODY()
	
	UPROPERTY()
	TMap<FName, FStageNode> Stages;

	FStageNode GetStage(FName StageID)
	{
		return Stages[StageID];
	}
};