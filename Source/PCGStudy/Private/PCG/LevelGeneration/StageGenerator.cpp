// Fill out your copyright notice in the Description page of Project Settings.


#include "PCG/LevelGeneration/StageGenerator.h"
#include "Debug/CustomLogCategories.h"

void UStageGenerator::GenerateStageGraph()
{
	for (UStageGenerationStep* Step:StageGenerationSteps)
	{
		if (!Step)
		{
			UE_LOG(PCG_Level,Error,TEXT("UStageGenerator::GenerateStageGraph--> Invalid Step Detected. Graph Gen failed"));
			break;
		}

		Step->ExecuteStep(StageGraph);
		FString Name =Step->GetExecutionName().ToString();
		UE_LOG(PCG_Level,Log,TEXT("UStageGenerator::GenerateStageGraph--> Execution: %s"),*Name );
	}

	UE_LOG(PCG_Level,Log,TEXT("UStageGenerator::GenerateStageGraph--> StageStep Execution loop completed"));
}
