// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PCG/LevelGeneration/StageGraph.h"
#include "UObject/NoExportTypes.h"
#include "StageGenerationStep.generated.h"

/*
	Modular step for stage generation
*/

UCLASS(Abstract, Blueprintable)
//Abstract==> making sure it is not actor to spawn on world?
class PCGSTUDY_API UStageGenerationStep : public UObject
{
	GENERATED_BODY()
	protected:
	UPROPERTY()
	FName ExecutionName;

public:
	virtual void ExecuteStep(FStageGraph& Grahp)PURE_VIRTUAL(UStageGenerationStep::ExecuteStep,)

	FName GetExecutionName() { return ExecutionName; }
};
