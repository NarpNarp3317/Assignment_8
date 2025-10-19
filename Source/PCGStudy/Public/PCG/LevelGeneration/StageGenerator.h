
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "PCG/LevelGeneration/StageGenerationStep.h"
#include "StageGenerator.generated.h"

/**
 * 
 */
UCLASS()
class PCGSTUDY_API UStageGenerator : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY()
	TArray<UStageGenerationStep*> StageGenerationSteps;

	UPROPERTY()
	FStageGraph StageGraph;

	UFUNCTION(BlueprintCallable)
	void GenerateStageGraph();
	
};
