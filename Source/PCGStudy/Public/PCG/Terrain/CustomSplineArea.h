
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CustomSplineArea.generated.h"

//forward declaration
class USplineComponent;

UCLASS()
class PCGSTUDY_API ACustomSplineArea : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ACustomSplineArea();
	
protected:
	UPROPERTY(visibleAnywhere, BlueprintReadWrite, Category = "Spline Area")// for base body
	TArray<USplineComponent*> OuterSplines;
	UPROPERTY(visibleAnywhere, BlueprintReadWrite, Category = "Spline Area")// f
	TArray<USplineComponent*> NegativeSplines;

	

	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	void SetPossibleEntrance();

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
