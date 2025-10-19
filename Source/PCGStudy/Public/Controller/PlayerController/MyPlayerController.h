// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Controller/IMC/IMC_Bundle.h"// 2 version storage struct
#include "MyPlayerController.generated.h"

//===== Forward Decleration ======//
class UEnhancedInputLocalPlayerSubsystem;
class UInputMappingContext;
class UInputAction;
class UUIManagerComponent;

UCLASS()
class PCGSTUDY_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMyPlayerController();

	//=== Confirmation ===//
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Input / Confirmation")
	bool bIsGamepad;//checking if the current imc is set on gamepad or pc
	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	FIMC_Bundle Movement_IMCBundle;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	FIMC_Bundle World_Interaction_IMCBundle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	FIMC_Bundle Camera_IMCBundle;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	FIMC_Bundle UI_Interaction_IMCBundle;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")// this will be kept while basic imc bundle is changed
	FIMC_Bundle Menu_IMCBundle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")// this will be kept while basic imc bundle is changed
	TArray<FIMC_Bundle> Custom_IMCBundles;// could be multiple custom imc layers
	

	UPROPERTY()
	APawn* PossessedPawn;
	UPROPERTY()
	ULocalPlayer* LocalPlayer;
	UPROPERTY()//for garbage system
	UEnhancedInputLocalPlayerSubsystem* Subsystem;

	//==== UI ====//
	UPROPERTY()
	UUIManagerComponent* UIManagerComp;
	
protected:
	virtual void BeginPlay() override;

	//==== functions ====//
public:
	//=== InputType Checking ===//
	virtual void SetupInputComponent() override;// set the mapping component
	void OnAnyInputPressed(FKey Key);// check if the input is from pc or gamepad( will return (is Gamepad?))

	virtual void OnPossess(APawn* NewPawn) override;
	
	UFUNCTION(BlueprintCallable)
	void Add_MappingContext_By_IMC_B(const FIMC_Bundle& IMC_B);
	void RemoveBundle(const FIMC_Bundle& IMC_B);
	
	bool SetIMC_B_By_Type(const FIMC_Bundle& IMC_B, const EIMC_B_Type Type);// this will set the Member variabbles IMC_Bs in here
	// it will return true if the setting is done, and false for failed attempt

	//=== Final Binding ===//
	void Bind_IMC_B_Actions(const FIMC_Bundle IMC_B) const;
	bool ValidCheck_IMC_B(const FIMC_Bundle& IMC_B) const;
	
	//===For setting the member variables ===//
	/*UFUNCTION(BlueprintCallable)
	void SetMovementIMCBundles(const FIMC_Bundle& IMC_B);
	UFUNCTION(BlueprintCallable)
	void SetWorld_Interaction_IMCBundles(const FIMC_Bundle& IMC_B);
	UFUNCTION(BlueprintCallable)
	void SetUIInteraction_IMCBundles(const FIMC_Bundle& IMC_B);
	UFUNCTION(BlueprintCallable)
	void SetMenu_IMCBundles(const FIMC_Bundle& IMC_B);
	UFUNCTION(BlueprintCallable)
	void AddCustom_IMCBundle(const FIMC_Bundle& IMC_B);*/

	//=== UI Manager ===//
	void ActivateUIManager();
	void DeactivateUIManager();

	UFUNCTION(BlueprintCallable)
	void AddMappingAndBindActions(const FIMC_Bundle& IMC_B);
};
