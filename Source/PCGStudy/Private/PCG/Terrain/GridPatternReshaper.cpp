// Fill out your copyright notice in the Description page of Project Settings.


#include "PCG/Terrain/GridPatternReshaper.h"
#include "Components/SplineComponent.h"
#include "DrawDebugHelpers.h"// for debug draw
#include "Debug/CustomLogCategories.h"


// Sets default values
AGridPatternReshaper::AGridPatternReshaper():
	GridWidth(3000),
	OffsetMax(100),
	RandomnessWeight(0.5),
	GridPattern(),// to make this blank --> need to make default constructor for str

	//==Debug ==// --> default
	bIsDebugDraw(false),
	DebugDrawTime(5.0f)
{
	PrimaryActorTick.bCanEverTick = false;// not needed-->

	Root=CreateDefaultSubobject<USceneComponent>("Root");
	SetRootComponent(Root);

	// generation setting
	bRunConstructionScriptOnDrag = false;// this will prevent updating generation when actor is dragged in the world
	
	/*//Temp grid
	GridPattern.GroundName = "TestPattern";
	GridPattern.GridTiles = {
		{0, 0}, {1, 0}, {0, 1}, {1, 1}
		};*/
}

void AGridPatternReshaper::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	

	ClearPreviousSplines(); //reset for safety
	
	if (GridPattern.GridTiles.Num() == 0)
	{
		UE_LOG(PCG_Level,Error,TEXT("AGroundBaseGenerator::OnConstruction--> no grid pattern to construct"));
		return;
	}

	if (!GenerateSplineFromGrid())
	{
		UE_LOG(PCG_Level,Error,TEXT("AGroundBaseGenerator::OnConstruction--> Spline Generation Failed"));
		return;
	}
	
	UE_LOG(PCG_Level,Warning,TEXT("AGroundBaseGenerator::OnConstruction--> Spline Generation is done Successfully"));
	
}

void AGridPatternReshaper::SetGridPattern(const FGridPattern& InPattern)
{
	GridPattern = InPattern;
	//GridPattern.UpdateGridPatternScale();// --> this will be automatically done when struct is used

	if (GridPattern.GridTiles.Num() >0)
	{
		GenerateSplineFromGrid();
	}
	else// no valid grid
	{
		ClearPreviousSplines();
	}
}

bool AGridPatternReshaper::GenerateSplineFromGrid()//wrapped function
{
	if (GridPattern.GridTiles.Num() <= 0)
	{
		UE_LOG(PCG_Level,Error,TEXT("AGroundBaseGenerator::GenerateSplineFromGrid--> no grid pattern to generate on"));
		return false;
	}

	ClearPreviousSplines();

	/*TArray<TArray<FVector>> Loops;// 2d array of spline points
	if (!FindEdgeLoops(Loops))
	{
		UE_LOG(PCG_Level,Error,TEXT("AGroundBaseGenerator::GenerateSplineFromGrid-->  Cannot Find Loop"));
		return false;
	}


	
	// valid loop exist 
	for (const TArray<FVector>& Loop: Loops)
	{
		AddSplineFromLoop(Loop);
	}
	// all done*/ //version 1~3

	TArray<FEdgeStr> Edges;
	CollectValidEdges(Edges);

	TArray<FEdgeStr> OuterEdges;
	FilterEdges(Edges, OuterEdges);

	TArray<TArray<FVector>> Loops;
	BuildEdgeLoops(OuterEdges, Loops);

	if (Loops.Num() == 0)
	{
		UE_LOG(PCG_Level,Error,TEXT("AGroundBaseGenerator::GenerateSplineFromGrid--> No Loops built"));
		return false;
	}
	// loop build is done


	TArray<TArray<FVector>> OuterLoops;
	TArray<TArray<FVector>> InnerLoops;

	for (int32 i = 0; i < Loops.Num(); i++)
	{
		bool bIsOuter = true;
		for (int32 j = 0; j < Loops.Num(); j++)
		{
			if (i == j) continue;

			if (IsPointInsidePolygon2D(Loops[i][0], Loops[j]))
			{
				bIsOuter = false;
				break;
			}
		}

		if (bIsOuter)
		{
			OuterLoops.Add(Loops[i]);
			UE_LOG(PCG_Level,Log, TEXT("Outer loop has been added."));
		}
			
		else
		{
			InnerLoops.Add(Loops[i]);
			UE_LOG(PCG_Level,Log, TEXT("Inverse loop has been added."));
		}
		
	}

	// --- Create outer splines ---
	for (const TArray<FVector>& Loop : OuterLoops)
	{
		USplineComponent* Spline = CreateSplineFromLoop(Loop);
		if (!Spline)
		{
			UE_LOG(PCG_Level,Error, TEXT("Outer loop Generation Failed."));
			continue;
		}
		UE_LOG(PCG_Level,Warning, TEXT("Outer loop has been Generated."));
		OuterSplines.Add(Spline);
	}

	// --- Create inner splines with parent assignment ---
	for (const TArray<FVector>& Loop : InnerLoops)
	{
		USplineComponent* Parent = FindParentLoop(Loop[0]);
		if (!Parent)
		{
			UE_LOG(LogTemp, Warning, TEXT("AGridPatternReshaper::GenerateSplineFromGrid-> Failed to find parent for inner loop"));
			continue;
		}

		USplineComponent* Spline = CreateSplineFromLoop(Loop);
		if (!Spline)
		{
			UE_LOG(PCG_Level,Error, TEXT("Inverse loop Generation Failed."));
			continue;
		}
		
		UE_LOG(PCG_Level,Warning, TEXT("Inverse loop has been Generated."));
		NegativeSplines.Add(FNegativeSplineLoop(Parent, Spline));
	}

	UE_LOG(PCG_Level,Warning, TEXT("OutLoop: %d, Inverse Loop: %d."),OuterSplines.Num(),NegativeSplines.Num());

	return true;
}

void AGridPatternReshaper::ClearPreviousSplines()
{
	for (USplineComponent* OuterLoop : OuterSplines)// clear body loop
	{
		if (!OuterLoop) continue;

		OuterLoop->DestroyComponent();
	}
	
	for (FNegativeSplineLoop& NegativeSpline : NegativeSplines)// clear inverse loop
	{
		if (!NegativeSpline.HoleLoop) continue;

		NegativeSpline.HoleLoop->DestroyComponent();
	}

	OuterSplines.Empty();// clear the storage
	NegativeSplines.Empty();//same
}

void AGridPatternReshaper::CollectValidEdges(TArray<FEdgeStr>& OutEdges)
{
	OutEdges.Empty();
	const float Half= GridWidth*0.5;
	const FVector Oirigin=GetActorLocation();

	for (const FIntPoint& Tile : GridPattern.GridTiles)
	{
		const FVector Center=Oirigin+FVector(Tile.X*GridWidth, Tile.Y*GridWidth, 0);
		
		FVector Corners[4]=
			{
			Center+FVector(-Half, -Half, 0),// bottom left corner
			Center+FVector(Half, -Half, 0),// bottom right corner
			Center+FVector(Half, Half, 0),// top right corner
			Center+FVector(-Half, Half, 0)// top left corner
			};

		//counter clockwise direction


		
		// Store edges (corners, counter-clockwise)
		OutEdges.Add({Corners[0], Corners[1]}); // bottom
		OutEdges.Add({Corners[1], Corners[2]}); // right
		OutEdges.Add({Corners[2], Corners[3]}); // top
		OutEdges.Add({Corners[3], Corners[0]}); // left


		
		/*//Edge MidPoint
		FVector MidBottom=(Corners[0]+Corners[1])/2;
		FVector MidRight=(Corners[1]+Corners[2])/2;
		FVector MidTop=(Corners[2]+Corners[3])/2;
		FVector MidLeft=(Corners[3]+Corners[0])/2;

		
		//Store EdgeLines
		OutEdges.Add({MidBottom,MidRight});// bottom edge
		OutEdges.Add({MidRight,MidTop});	// right edge
		OutEdges.Add({MidTop,MidLeft});//top edge
		OutEdges.Add({MidLeft, MidBottom});	// left edge*/
	}
}

void AGridPatternReshaper::FilterEdges(const TArray<FEdgeStr>& InEdges, TArray<FEdgeStr>& OutFiltered) const
{
	OutFiltered.Empty();//reset first in case

	for (int32 i=0;i<InEdges.Num();++i)
	{
		int32 Count=0;
		for (int32 j=0; j < InEdges.Num();++j)
		{
			if (InEdges[i]==InEdges[j])// use custom operation == for this!
			{
				Count++;
			}
		}

		
		//debug for edge filtering
		const FEdgeStr& Edge = InEdges[i];
		FVector A = Edge.StartPoint;
		FVector B = Edge.EndPoint;
		
		FColor LineColor = FColor::Red;//Overlapped more than once (filtered out)
		if (Count == 1)
			LineColor = FColor::Green;// - Green: Unique (kept)
		else if (Count == 2)
			LineColor = FColor::Yellow;// Appears twice (shared edge)

		if (bIsDebugDraw)
		{
			DrawDebugLine(GetWorld(), A, B, LineColor, false, DebugDrawTime, 0, 5);

			// on a corner
			DrawDebugSphere(GetWorld(), A, 8.f, 8, LineColor, false, DebugDrawTime);
			DrawDebugSphere(GetWorld(), B, 8.f, 8, LineColor, false, DebugDrawTime);
		}


		if (Count ==1)// only add edges that overlapped once!
		{
			OutFiltered.Add(InEdges[i]);
		}
	}
}

void AGridPatternReshaper::BuildEdgeLoops(const TArray<FEdgeStr>& FilteredEdges, TArray<TArray<FVector>>& OutLoops)
{
    struct FLoopEdge
    {
        FVector Start, End;
        bool bIsUsed = false;
    };

    TArray<FLoopEdge> LoopEdges;
    for (const FEdgeStr& Edge : FilteredEdges)
    {
        LoopEdges.Add({ Edge.StartPoint, Edge.EndPoint, false });
    }

    OutLoops.Empty(); // reset

    const float Tolerance = 0.1f;

    while (true)
    {
        int32 StartIndex = INDEX_NONE;
        for (int32 i = 0; i < LoopEdges.Num(); ++i)
        {
            if (!LoopEdges[i].bIsUsed)
            {
                StartIndex = i;
                break;
            }
        }

        if (StartIndex == INDEX_NONE)
            break; // all edges used

        TArray<FVector> Loop;
        FLoopEdge* CurrentLoop = &LoopEdges[StartIndex];
        CurrentLoop->bIsUsed = true;
        Loop.Add(CurrentLoop->Start);
        Loop.Add(CurrentLoop->End);

        while (true)
        {
            bool bFoundNext = false;
            for (FLoopEdge& Edge : LoopEdges)
            {
                if (Edge.bIsUsed)
                    continue;

                if (Edge.Start.Equals(Loop.Last(), Tolerance))
                {
                    Loop.Add(Edge.End);
                    Edge.bIsUsed = true;
                    bFoundNext = true;
                    break;
                }
                else if (Edge.End.Equals(Loop.Last(), Tolerance))
                {
                    Loop.Add(Edge.Start);
                    Edge.bIsUsed = true;
                    bFoundNext = true;
                    break;
                }
            }

            if (!bFoundNext || Loop.Last().Equals(Loop[0], Tolerance))
                break;
        }

        // --- Clean the loop ---
        // Remove duplicate consecutive points
        for (int32 i = Loop.Num() - 1; i > 0; --i)
        {
            if (Loop[i].Equals(Loop[i - 1], Tolerance))
            {
                Loop.RemoveAt(i);
            }
        }

        // Remove last point if it equals first (spline SetClosedLoop will handle closure)
        if (Loop.Num() >= 3 && Loop.Last().Equals(Loop[0], Tolerance))
        {
            Loop.Pop();
        }

        if (Loop.Num() >= 3)
        {
            OutLoops.Add(Loop);
        }
    }
}

bool AGridPatternReshaper::IsLoopClockwise(const TArray<FVector>& InPoints) const
{
	if (InPoints.Num()<3)
	{
		UE_LOG(PCG_Level,Error, TEXT("AGridPatternReshaper::IsLoopClockwise--> Not enough point found for forming loop"));
		return false;
	}

	float Sum=0;

	for (int32 i = 0; i < InPoints.Num(); ++i)
	{
		const FVector2D Current(InPoints[i].X, InPoints[i].Y);
		const FVector2D Next(InPoints[(i + 1) % InPoints.Num()].X, InPoints[(i + 1) % InPoints.Num()].Y);

		Sum += (Next.X - Current.X) * (Next.Y + Current.Y);
	}

	return Sum<0;// if Sum<0 clock wise(outer loop), Sum>o counter clock wise(inner negative loop)
}

/*bool AGridPatternReshaper::IsLoopClockwise(const TArray<FEdgeStr>& InEdges) const
{
	float TotalTurn=0;

	for (const FEdgeStr& Edge : InEdges)// the angle of the grid is 90 degree.
	{
		FVector Direction=Edge.EndPoint-Edge.StartPoint;
		TotalTurn+=Direction.X* Direction.Y;
	}

	return TotalTurn<0;// positive== counter clock wise / negative == clock wise
}*/

/*
void AGridPatternReshaper::FindEdgeLoops(TArray<TArray<FVector>>& OutLoops)
{
	const float Half= GridWidth* 0.5f;//--> for finding center point
	const FVector OriginPoint=GetActorLocation();

	//temp str for edge detection
	struct FTempEdge
	{
		FVector A, B;

		bool operator ==(const FTempEdge& Other) const// define custom operation to use in here
		{
			return	(A.Equals(Other.A, 0.1f) && B.Equals(Other.B, 0.1f))	||
					(A.Equals(Other.B, 0.1f) && B.Equals(Other.A, 0.1f));
		}
	};

	TArray<FTempEdge> EveryEdge;

	for (const FIntPoint& Tile: GridPattern.GridTiles)
	{
		const FVector TileCenter=OriginPoint+FVector(Tile.X*GridWidth, Tile.Y*GridWidth,0);

		// counter clockwise order
		FVector Corners[4]=
			{
			TileCenter+FVector(-Half, -Half, 0),//bottom left
			TileCenter+FVector(Half, -Half, 0),// bottom right
			TileCenter+FVector(Half, Half, 0),// top right
			TileCenter+FVector(-Half, Half, 0)//top left
			};

		EveryEdge.Add({Corners[0], Corners[1]});// bottom edge
		EveryEdge.Add({Corners[1], Corners[2]});// right edge
		EveryEdge.Add({Corners[2], Corners[3]});//top edge
		EveryEdge.Add({Corners[3], Corners[0]});// left edge
		
	}

	//Remove Overlapping Edges

	TArray<FTempEdge> OuterEdges;// the valid edges

	for (int32 i=0; i<EveryEdge.Num(); i++)
	{
		int32 Count=0;
		for (int32 j=0; j<EveryEdge.Num(); j++)
		{
			if (EveryEdge[i]==EveryEdge[j])
			{
				Count++;
			}
		}
		if (Count==1)//only appeared once-->Outer Edge
		{
			OuterEdges.Add(EveryEdge[i]);
		}
	}

	if (OuterEdges.Num() == 0)
	{
		UE_LOG(PCG_Level, Error, TEXT("AGridPatternReshaper::FindEdgeLoops-->No Outer edges found"));
		return;
	}
	// outer edge stored

	//connect Edges into Loops

	struct FLoopEdge
	{
		FVector A, B;
		bool bUsed=false;
	};

	TArray<FLoopEdge> LoopEdges;
	for (auto& Edge: OuterEdges)
	{
		LoopEdges.Add({Edge.A, Edge.B,false});
	}

	while (true)
	{
		int32 StartIndex=0;
		for (int32 i=0; i<LoopEdges.Num(); i++)
		{
			if (!LoopEdges[i].bUsed)
			{
				StartIndex=i;
				break;
			}
		}

		if (StartIndex == 0) break;// all edges are used

		TArray<FVector> LoopCoords;
		FLoopEdge* CurrentLoopEdge=&LoopEdges[StartIndex];
		CurrentLoopEdge->bUsed=true;
		LoopCoords.Add(CurrentLoopEdge->A);
		LoopCoords.Add(CurrentLoopEdge->B);

		while (true)
		{
			bool bFoundNext=false;

			for (FLoopEdge& Edge: LoopEdges)
			{
				if (Edge.bUsed) continue;

				if (Edge.A.Equals(LoopCoords.Last(), 0.1f))
				{
					LoopCoords.Add(Edge.B);
					Edge.bUsed=true;
					bFoundNext=true;
					break;// leave the loop
				}
				else if (Edge.B.Equals(LoopCoords.Last(), 0.1f))
				{
					LoopCoords.Add(Edge.A);
					Edge.bUsed=true;
					bFoundNext=true;
					break;// leave the loop
				}
			}

			if (!bFoundNext||LoopCoords.Last().Equals(LoopCoords[0], 0.1f))
				break;
		}

		if (LoopCoords.Num()>=3)
		{
			OutLoops.Add(LoopCoords);
		}
	}

	//==== Debug Draw ===//
	if (bIsDebugDraw)
	{
		for (const TArray<FVector>& Loop: OutLoops)
		{
			for (int32 i=0; i<Loop.Num(); i++)
			{
				int32 NextIndex=(i+1)%Loop.Num();
				float DrawTime=5;
				FColor DebugColor=FColor::Green;
				DrawDebugLine(GetWorld(), Loop[i], Loop[NextIndex], DebugColor,false, DrawTime,0,2);
			}
		}
	}

}
*/ //--> version 1

/*
void AGridPatternReshaper::FindEdgeLoops(TArray<TArray<FVector>>& OutLoops)
{
    const float Half = GridWidth * 0.5f;
    const FVector Origin = GetActorLocation();

    // -------------------------------
    //Collect all edges from tiles
    // -------------------------------
    struct FTempEdge
    {
        FVector A, B;

        bool operator==(const FTempEdge& Other) const
        {
            return (A.Equals(Other.A, 0.1f) && B.Equals(Other.B, 0.1f)) ||
                   (A.Equals(Other.B, 0.1f) && B.Equals(Other.A, 0.1f));
        }
    };

    TArray<FTempEdge> AllEdges;

    for (const FIntPoint& Tile : GridPattern.GridTiles)
    {
        const FVector TileCenter = Origin + FVector(Tile.X * GridWidth, Tile.Y * GridWidth, 0);

        FVector Corners[4] = {
            TileCenter + FVector(-Half, -Half, 0), // bottom-left
            TileCenter + FVector(Half, -Half, 0),  // bottom-right
            TileCenter + FVector(Half, Half, 0),   // top-right
            TileCenter + FVector(-Half, Half, 0)   // top-left
        };

        // 4 edges in clockwise order
        AllEdges.Add({Corners[0], Corners[1]});
        AllEdges.Add({Corners[1], Corners[2]});
        AllEdges.Add({Corners[2], Corners[3]});
        AllEdges.Add({Corners[3], Corners[0]});
    }

    // -------------------------------------------
    // Remove overlapping (shared) / inner edges
    // -------------------------------------------
    TArray<FTempEdge> OuterEdges;

    for (int32 i = 0; i < AllEdges.Num(); i++)
    {
        int32 Count = 0;
        for (int32 j = 0; j < AllEdges.Num(); j++)
        {
            if (AllEdges[i] == AllEdges[j])
            {
                Count++;
            }
        }

        if (Count == 1) // appears only once -> outer edge
        {
            OuterEdges.Add(AllEdges[i]);
        }
    }

    if (OuterEdges.Num() == 0)
    {
        UE_LOG(PCG_Level, Error, TEXT("AGridPatternReshaper::FindEdgeLoops-->No Outer edges found"));
        return;
    }

    // ---------------------------
    //Chain edges into loops
    // ---------------------------
    struct FLoopEdge
    {
        FVector A, B;
        bool bUsed = false;
    };

    TArray<FLoopEdge> LoopEdges;
    for (auto& E : OuterEdges)
    {
        LoopEdges.Add({E.A, E.B, false});
    }

    while (true)
    {
        // find unused edge
        int32 StartIdx = INDEX_NONE;
        for (int32 i = 0; i < LoopEdges.Num(); i++)
        {
            if (!LoopEdges[i].bUsed)
            {
                StartIdx = i;
                break;
            }
        }
        if (StartIdx == INDEX_NONE)
            break; // all edges used

        TArray<FVector> Loop;
        FLoopEdge* Current = &LoopEdges[StartIdx];
        Current->bUsed = true;
        Loop.Add(Current->A);
        Loop.Add(Current->B);

        while (true)
        {
            bool bFoundNext = false;
            for (FLoopEdge& Edge : LoopEdges)
            {
                if (Edge.bUsed) continue;

                if (Edge.A.Equals(Loop.Last(), 0.1f))
                {
                    Loop.Add(Edge.B);
                    Edge.bUsed = true;
                    bFoundNext = true;
                    break;
                }
                else if (Edge.B.Equals(Loop.Last(), 0.1f))
                {
                    Loop.Add(Edge.A);
                    Edge.bUsed = true;
                    bFoundNext = true;
                    break;
                }
            }

            if (!bFoundNext || Loop.Last().Equals(Loop[0], 0.1f))
                break;
        }

        if (Loop.Num() >= 3)
        {
            // -----------------
            //  add midpoint offset for randomness
            // -----------------
            for (int32 i = 0; i < Loop.Num(); i++)
            {
                int32 Next = (i + 1) % Loop.Num();
                FVector EdgeDir = (Loop[Next] - Loop[i]).GetSafeNormal();
                FVector Mid = (Loop[i] + Loop[Next]) * 0.5f;
                FVector Perp = FVector::CrossProduct(EdgeDir, FVector::UpVector);
                float Offset = FMath::RandRange(-OffsetMax, OffsetMax) * RandomnessWeight;
                Mid += Perp * Offset;
                Loop.Insert(Mid, i + 1);
                i++; // skip inserted
            }

            OutLoops.Add(Loop);
        }
    }

    // ------------------------------
    //  Debug Draw
    // ------------------------------
    if (bIsDebugDraw)
    {
        for (const TArray<FVector>& Loop : OutLoops)
        {
            for (int32 i = 0; i < Loop.Num(); i++)
            {
                int32 Next = (i + 1) % Loop.Num();
                DrawDebugLine(GetWorld(), Loop[i], Loop[Next], FColor::Green, false, 5.f, 0, 2.f);
            }
        }
    }
}
*/ //--> version 2
/*
void AGridPatternReshaper::FindEdgeLoops(TArray<TArray<FVector>>& OutLoops)
{
    const float Half = GridWidth * 0.5f;
    const FVector Origin = GetActorLocation();

    struct FTempEdge
    {
        FVector A, B;
        bool operator==(const FTempEdge& Other) const
        {
            return (A.Equals(Other.A, 0.1f) && B.Equals(Other.B, 0.1f)) ||
                   (A.Equals(Other.B, 0.1f) && B.Equals(Other.A, 0.1f));
        }
    };

    // Collect all edges
    TArray<FTempEdge> AllEdges;
    for (const FIntPoint& Tile : GridPattern.GridTiles)
    {
        const FVector TileCenter = Origin + FVector(Tile.X * GridWidth, Tile.Y * GridWidth, 0);

        FVector Corners[4] = {
            TileCenter + FVector(-Half, -Half, 0),
            TileCenter + FVector(Half, -Half, 0),
            TileCenter + FVector(Half, Half, 0),
            TileCenter + FVector(-Half, Half, 0)
        };

        // Clockwise
        AllEdges.Add({Corners[0], Corners[1]});
        AllEdges.Add({Corners[1], Corners[2]});
        AllEdges.Add({Corners[2], Corners[3]});
        AllEdges.Add({Corners[3], Corners[0]});
    }

    // Remove shared edges
    TArray<FTempEdge> OuterEdges;
    for (int32 i = 0; i < AllEdges.Num(); ++i)
    {
        int32 Count = 0;
        for (int32 j = 0; j < AllEdges.Num(); ++j)
        {
            if (AllEdges[i] == AllEdges[j])
                Count++;
        }

        if (Count == 1)
            OuterEdges.Add(AllEdges[i]);
    }

    if (OuterEdges.Num() == 0)
    {
        UE_LOG(PCG_Level, Warning, TEXT("No Outer Edges Found."));
        return;
    }

    // Build adjacency map
    TMap<FVector, TArray<FVector>> Adjacency;
    for (const auto& Edge : OuterEdges)
    {
        Adjacency.FindOrAdd(Edge.A).Add(Edge.B);
        Adjacency.FindOrAdd(Edge.B).Add(Edge.A);
    }

    // Helper: find next connected vertex
    auto FindNext = [&](const FVector& Current, const FVector& Prev)
    {
        const TArray<FVector>* Neighbors = Adjacency.Find(Current);
        if (!Neighbors) return FVector::ZeroVector;

        for (const FVector& N : *Neighbors)
        {
            if (!N.Equals(Prev, 0.1f))
                return N;
        }
        return FVector::ZeroVector;
    };

    // Loop construction
    TSet<FVector> Visited;
    for (const auto& Pair : Adjacency)
    {
        const FVector Start = Pair.Key;
        if (Visited.Contains(Start))
            continue;

        TArray<FVector> Loop;
        FVector Current = Start;
        FVector Prev = FVector::ZeroVector;

        while (true)
        {
            Loop.Add(Current);
            Visited.Add(Current);

            FVector Next = FindNext(Current, Prev);
            if (Next.IsZero() || Next.Equals(Start, 0.1f))
            {
                Loop.Add(Start); // close loop
                break;
            }

            Prev = Current;
            Current = Next;
        }

        if (Loop.Num() >= 4)
        {
            // Optional: Add midpoint offset randomness
            if (OffsetMax > 0)
            {
                for (int32 i = 0; i < Loop.Num() - 1; ++i)
                {
                    FVector Mid = (Loop[i] + Loop[i + 1]) * 0.5f;
                    FVector EdgeDir = (Loop[i + 1] - Loop[i]).GetSafeNormal();
                    FVector Perp = FVector::CrossProduct(EdgeDir, FVector::UpVector);
                    float Offset = FMath::RandRange(-OffsetMax, OffsetMax) * RandomnessWeight;
                    Mid += Perp * Offset;
                    Loop.Insert(Mid, i + 1);
                    i++;
                }
            }

            OutLoops.Add(Loop);
        }
    }

    // Sort loops by area (outer first, holes second)
    OutLoops.Sort([](const TArray<FVector>& A, const TArray<FVector>& B)
    {
        auto PolygonArea = [](const TArray<FVector>& Poly)
        {
            double Area = 0;
            for (int32 i = 0; i < Poly.Num() - 1; i++)
            {
                Area += (Poly[i].X * Poly[i + 1].Y - Poly[i + 1].X * Poly[i].Y);
            }
            return Area * 0.5;
        };
        return FMath::Abs(PolygonArea(A)) > FMath::Abs(PolygonArea(B));
    });

    // Debug draw
    if (bIsDebugDraw)
    {
        for (const TArray<FVector>& Loop : OutLoops)
        {
            for (int32 i = 0; i < Loop.Num() - 1; ++i)
            {
                DrawDebugLine(GetWorld(), Loop[i], Loop[i + 1], FColor::Cyan, false, 10, 0, 2);
            }
        }
    }
}
*/// version 3

/*void AGridPatternReshaper::AddSplineFromLoop(const TArray<FVector>& Loop)
{
	if (Loop.Num()< 4)
	{
		UE_LOG(PCG_Level,Error,TEXT("GroundBaseGenerator::AddSplineFromLoop --> Not enough Spline point to make loop"));
		return;
	}

	USplineComponent* Spline= NewObject<USplineComponent>(this);
	Spline->RegisterComponent();// always! new--> register!
	Spline-> SetClosedLoop(true);
	Spline-> SetMobility(EComponentMobility::Movable);
	Spline->AttachToComponent(Root,FAttachmentTransformRules::KeepRelativeTransform);

	
	for (int32 i=0;i<Loop.Num();++i)
	{
		int32 NextPoint=(i+1)%Loop.Num();//-->
		FVector SplinePoint=GetRanomizedPontOnEdge(Loop[i],Loop[NextPoint]);
		Spline->AddSplinePoint(SplinePoint, ESplineCoordinateSpace::World, false);

		if (bIsDebugDraw)// draw spline point
		{
			float DebugSphereRadius=5;
			FColor DebugColor=FColor::Yellow;
			
			DrawDebugSphere(GetWorld(), SplinePoint, DebugSphereRadius,8,DebugColor,false,DebugDrawTime,0,3 );
		}
		
	}

	Spline->UpdateSpline();
	OuterSplines.Add(Spline);
	
	if (bIsDebugDraw)// draw spline connection
	{
		for (int32 i=0; i<Loop.Num(); ++i)
		{
			int Next= (i+1)%Loop.Num();
			FColor DebugColor=FColor::Yellow;
			float LineThickness=2;
			
			DrawDebugLine(GetWorld(), Loop[i],Loop[Next], DebugColor, false,DebugDrawTime,0,LineThickness);
		}
	}
}*/

bool AGridPatternReshaper::IsPointInsidePolygon2D(const FVector& Point, const TArray<FVector>& Polygon) const
{
	FVector2D P(Point.X, Point.Y);
	bool bInside = false;
	for (int32 i = 0, j = Polygon.Num() - 1; i < Polygon.Num(); j = i++)
	{
		FVector2D Vi(Polygon[i].X, Polygon[i].Y);
		FVector2D Vj(Polygon[j].X, Polygon[j].Y);

		if ((Vi.Y > P.Y) != (Vj.Y > P.Y) &&
			P.X < (Vj.X - Vi.X) * (P.Y - Vi.Y) / (Vj.Y - Vi.Y + KINDA_SMALL_NUMBER) + Vi.X)
		{
			bInside = !bInside;
		}
	}
	return bInside;
}

USplineComponent* AGridPatternReshaper::CreateSplineFromLoop(const TArray<FVector>& Loop)
{
	if (Loop.Num()< 4)
	{
		UE_LOG(PCG_Level,Error,TEXT("GroundBaseGenerator::AddSplineFromLoop --> Not enough Spline point to make loop"));
		return nullptr;
	}
	
	USplineComponent* Spline= NewObject<USplineComponent>(this);
	Spline->RegisterComponent();// always! new--> register!
	
	Spline->ClearSplinePoints(false);// to delete the default start and end points
	
	//Spline-> SetClosedLoop(true);--> move to back of the function--> 
	Spline-> SetMobility(EComponentMobility::Movable);
	Spline->AttachToComponent(Root,FAttachmentTransformRules::KeepRelativeTransform);

	
	TArray<FVector> SplineLoopPoints;// for debug drawing

	int32 EdgesCount = Loop.Num();
	for (int32 i = 0; i < EdgesCount; ++i)
	{
		int32 NextPoint = (i + 1) % Loop.Num(); // wrap around
		FVector WorldStartPoint = Loop[i];
		FVector WorldEndPoint = Loop[NextPoint];

		FVector SplinePoint = GetRanomizedPontOnEdge(WorldStartPoint, WorldEndPoint);
		SplineLoopPoints.Add(SplinePoint);
		Spline->AddSplinePoint(SplinePoint, ESplineCoordinateSpace::World,false);
		
		if (bIsDebugDraw)
		{
			//Debug for point location
			FColor Color = FColor::Blue;
			DrawDebugSphere(GetWorld(),  SplinePoint, 20.f, 12,Color , false, DebugDrawTime);
		}
	}
	
	Spline-> SetClosedLoop(true);
	//Spline-> SetClosedLoop(false);//temp --> to check start
	Spline->UpdateSpline();
	//OuterSplines.Add(Spline);
	
	if (bIsDebugDraw)
	{
		// --- Draw spheres along actual spline points in order ---
		int32 NumPoints =  SplineLoopPoints.Num();
		for (int32 i = 0; i < NumPoints; ++i)
		{
			float Alpha = float(i) / float(NumPoints - 1); // 0=start, 1=end
			FColor Color = FColor::MakeRedToGreenColorFromScalar(Alpha);// lerp color with scalar value(const 1)#1#

			FLinearColor StartColor = FLinearColor::Green;
			FLinearColor EndColor = FLinearColor::Red;
			FLinearColor LerpColor = FLinearColor::LerpUsingHSV(StartColor, EndColor, Alpha);
			
			DrawDebugSphere(GetWorld(),  SplineLoopPoints[i], 10.f, 12, LerpColor.ToFColor(true), false, DebugDrawTime);

			// Line between points
			int32 Next = (i + 1) % NumPoints;
			DrawDebugLine(GetWorld(),  SplineLoopPoints[i],  SplineLoopPoints[Next], LerpColor.ToFColor(true), false, DebugDrawTime, 0, 4.f);
		}

		// --- raw corners
		for (const FVector& Corner : Loop)
		{
			DrawDebugSphere(GetWorld(), Corner, 15.f, 12, FColor::Red, false, DebugDrawTime);
		}
	}

	//all done
	return Spline;
}


FVector AGridPatternReshaper::GetRanomizedPontOnEdge(const FVector& StartPoint, const FVector& EndPoint) const
{
	FVector RandMidPoint= (StartPoint+ EndPoint)/2;// the default base coord of spline point will be in the middle of edge(start, end)

	FVector EdgeDirection=(EndPoint-StartPoint).GetSafeNormal();

	//FVector PointLerp = FVector::Lerp(StartPoint,EndPoint, RandomnessWeight);--> something like this
	
	FVector Perp= FVector::CrossProduct(EdgeDirection,FVector::UpVector);

	float Offset=FMath::FRandRange(-OffsetMax,OffsetMax)*RandomnessWeight;
	RandMidPoint+=Perp*Offset;
	
	/*
	RandMidPoint+= (StartPoint- EndPoint).GetSafeNormal()*RandOffsetAlongEdge*(GridWidth/2);

	FVector2D Rand2D= FVector2D(FMath::FRandRange(-OffsetMax,OffsetMax),FMath::FRandRange(-OffsetMax,OffsetMax));

	RandMidPoint.X=Rand2D.X;
	RandMidPoint.Y=Rand2D.Y;*/

	return RandMidPoint;
}

USplineComponent* AGridPatternReshaper::FindParentLoop(const FVector& Point)
{
	if (OuterSplines.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("AGridPatternReshaper::FindParentLoop-> No outer splines exist."));
		return nullptr;
	}

	FVector2D Point2D(Point.X, Point.Y);

	for (USplineComponent* OuterSpline : OuterSplines)
	{
		if (!OuterSpline) continue;

		// Collect spline points
		TArray<FVector2D> Vertices2D;
		const int32 NumPoints = OuterSpline->GetNumberOfSplinePoints();
		for (int32 i = 0; i < NumPoints; ++i)
		{
			FVector Loc = OuterSpline->GetLocationAtSplinePoint(i, ESplineCoordinateSpace::World);
			Vertices2D.Add(FVector2D(Loc.X, Loc.Y));
		}

		// Run point-in-polygon test
		bool bInside = false;
		for (int32 i = 0, j = Vertices2D.Num() - 1; i < Vertices2D.Num(); j = i++)
		{
			const FVector2D& Vi = Vertices2D[i];
			const FVector2D& Vj = Vertices2D[j];

			const bool bIntersect = ((Vi.Y > Point2D.Y) != (Vj.Y > Point2D.Y)) &&
				(Point2D.X < (Vj.X - Vi.X) * (Point2D.Y - Vi.Y) / (Vj.Y - Vi.Y + KINDA_SMALL_NUMBER) + Vi.X);

			if (bIntersect)
				bInside = !bInside;
		}

		if (bInside)
			return OuterSpline; // Found parent
	}


	UE_LOG(LogTemp, Warning, TEXT("AGridPatternReshaper::FindParentLoop->Failed to find parent"));
	return nullptr; 
}

/*void AGridPatternReshaper::CreateSplineFromEdges(const TArray<FEdgeStr>& Edges)
{
	USplineComponent* Spline= NewObject<USplineComponent>(this);
	Spline->RegisterComponent();
	Spline->AttachToComponent(Root,FAttachmentTransformRules::KeepRelativeTransform);

	for (const FEdgeStr& Edge : Edges)
	{
		FVector Point=GetRanomizedPontOnEdge(Edge.StartPoint, Edge.EndPoint);
		Spline->AddSplinePoint(Point, ESplineCoordinateSpace::World, false);

		//Draw Debug point
		if (bIsDebugDraw)
		{
			float DebugSphereRadius=5;
			FColor DebugColor=FColor::Yellow;
			
			DrawDebugSphere(GetWorld(), Point, DebugSphereRadius,8,DebugColor,false,DebugDrawTime,0,3 );
		}
	}
	//end of loop

	Spline->SetClosedLoop(true);
	Spline->UpdateSpline();
	GeneratedSplines.Add(Spline);
}*/
