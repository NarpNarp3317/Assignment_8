// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GridPattern.h"
#include "GridPatternReshaper.generated.h"
/*
	this will be used for generating the base ground shape from the gird based shapes--> resahpe by the spline with randomness params
	
*/
//forward declare
class USplineComponent;

struct FEdgeStr
{
	FVector StartPoint;
	FVector EndPoint;

	//FEdgeStr() {}
	FEdgeStr(const FVector& InA, const FVector& InB) : StartPoint(InA), EndPoint(InB) {}

	//define operator in here
	bool operator==(const FEdgeStr& Other) const
	{
		return (StartPoint.Equals(Other.StartPoint,0.1)) && (EndPoint.Equals(Other.EndPoint,0.1)) ||
			   (StartPoint.Equals(Other.EndPoint,0.1)) && (EndPoint.Equals(Other.StartPoint,0.1));
	}
		
};

USTRUCT(BlueprintType)
struct FNegativeSplineLoop
{
	GENERATED_BODY()

	FNegativeSplineLoop():
	ParentLoop(nullptr), HoleLoop(nullptr)
	{};

	FNegativeSplineLoop(USplineComponent* Parent, USplineComponent* Hole):
	ParentLoop(Parent), HoleLoop(Hole)
	{};

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spline")
	USplineComponent* ParentLoop;// where hole belongs
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Spline")
	USplineComponent* HoleLoop;//self
};



UCLASS()
class PCGSTUDY_API AGridPatternReshaper : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AGridPatternReshaper();

protected:

	//make root manually in here
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PCG_Grid")
	USceneComponent* Root;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG_Grid")
	float GridWidth;// basically tile size
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG_Grid")
	float OffsetMax;

	/*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG_Grid")
	float EdgeAlongRandomnessWeight;*/
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG_Grid")
	float RandomnessWeight;
	

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PCG_Grid")
	TArray<USplineComponent*> OuterSplines;// the outer spline, the loop for base, there can be more than one

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PCG_Grid")
	TArray<FNegativeSplineLoop> NegativeSplines;// when there are possible holes in the ground
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PCG_Grid")
	FGridPattern GridPattern;// base layout of the ground foundation
	// storage for generated 
	
	//===== Debug =====//
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG_Grid")
    bool bIsDebugDraw;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG_Grid")
	float DebugDrawTime;
    	
public:

	virtual void OnConstruction(const FTransform& Transform) override;// contructor for level generation

	UFUNCTION(BlueprintCallable, Category = "PCG_Grid | Generation")
	void SetGridPattern(const FGridPattern& InPattern);

	UFUNCTION(BlueprintCallable, Category = "PCG_Grid | Generation")
	bool GenerateSplineFromGrid();

protected:
	
	void ClearPreviousSplines();
	//void FindEdgeLoops(TArray<TArray<FVector>>& OutLoops );

	void CollectValidEdges(TArray<FEdgeStr>& OutEdges);
	void FilterEdges(const TArray<FEdgeStr>& InEdges, TArray<FEdgeStr>& OutEdges) const;
	void BuildEdgeLoops(const TArray<FEdgeStr>& FilteredEdges, TArray<TArray<FVector>>& OutLoops);

	//=== Checking if the loop is inverse or not ====//
	//bool IsLoopClockwise(const TArray<FEdgeStr>& InEdges) const;

	bool IsLoopClockwise(const TArray<FVector>& InPoints) const;

	//--- Wrapper function ---//
	//bool FindEdgeLoops(TArray<TArray<FVector>>& OutLoops );
	bool IsPointInsidePolygon2D(const FVector& Point, const TArray<FVector>& Polygon) const;
	
	USplineComponent* CreateSplineFromLoop(const TArray<FVector>& Loop);
	FVector GetRanomizedPontOnEdge(const FVector& A, const FVector& B) const;
	
	
	USplineComponent* FindParentLoop(const FVector & Point);


	
	
	



	

	//bool IsOuterEdge(const FVector2D& Tile, const FVector2D& Direction, const TSet<FVector2d>& OccupiedTiles);

	
};
