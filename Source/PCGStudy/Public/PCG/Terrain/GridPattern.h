
#pragma once

#include "CoreMinimal.h"
#include "GridPattern.generated.h"

/*
	this is the struct that holds the grid pattern shapes
	TArray<FIntPoint> grid point
 */


UENUM()
enum class EGroundScale:uint8
{
	None UMETA(DisplayName="None"),
	Small UMETA(DisplayName = "Small"),
	Medium UMETA(DisplayName = "Medium"),
	Large UMETA(DisplayName = "Large")
};



USTRUCT(BlueprintType)
struct FGridPattern
{
	GENERATED_BODY()

	FGridPattern(FName Name, TArray<FIntPoint> Tiles):
	GroundName(Name), GridTiles(Tiles)
	{
		UpdateGridPatternScale();
	}
	FGridPattern():
	GroundName((NAME_None))//, GroundScale(EGroundScale::None)
	{
		UpdateGridPatternScale();
		GridTiles.Empty();
	};
	

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridPattern")
	FName GroundName;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GridPattern")// this will be automatially set in the pattern reshaper
	EGroundScale GroundScale;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GridPattern")
	TArray<FIntPoint> GridTiles;


	void UpdateGridPatternScale()// use this function to set the grid scale of the pattern
	{
		const int32 TileCount= GridTiles.Num();

		int32 SmallMax=2, MediumMax=4;// lare would be beyond the medium max

		
		if (TileCount <= 0)
		{
			GroundScale = EGroundScale::None;
		}
		else if (TileCount <= SmallMax)
		{
			GroundScale = EGroundScale::Small;
		}
		else if (TileCount <= MediumMax)
		{
			GroundScale = EGroundScale::Medium;
		}
		else
		{
			GroundScale = EGroundScale::Large;
		}
	}
};

