// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/PlayerController/MyPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Controller/UI/UIManagerComponent.h"
#include "Debug/CustomLogCategories.h"

AMyPlayerController::AMyPlayerController():
	//== Clarification ===//
	bIsGamepad(false),
	//=== IMC ===//
	PossessedPawn(nullptr),
	LocalPlayer(nullptr),
	Subsystem(nullptr),

	//=== UI ===//
	UIManagerComp(nullptr)
{
}
void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::BeginPlay->BeginPlay"));

	//==== Get subsystem =====//
	LocalPlayer=GetLocalPlayer();
	if (!LocalPlayer)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::BeginPlay->Local Player Invalid"));
		return;//check if local player is valid
	}
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::BeginPlay->Local Player Successfully settled"));
	
	Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!Subsystem)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::BeginPlay->Subsystem Invalid"));
		return;// check if subsystem is valid
	}
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::BeginPlay->Subsystem Successfully settled"));
	UE_LOG(IMC_Log,Warning,TEXT("AMyPlayerController::BeginPlay->Controller IMC Setting Completed"));
}
//===== GamePad or PC Checking =====//----------------------------------------------------------------------------------
void AMyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)//member varaible of parent of this class
	{
		
		//this is only for checking which button is pressed. not to pawn function
		InputComponent->BindKey(EKeys::AnyKey, IE_Pressed,this, &AMyPlayerController::OnAnyInputPressed);
		// bind to any updated key, when its pressed, call OnanyInputPressed function from this
		UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::BeginPlay->Binding OnAnyInputPressed Completed"));
	}
	UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::BeginPlay->Invalid IC in SetupInputComponent for Checking GP or PC"));
}

void AMyPlayerController::OnAnyInputPressed(FKey Key)
{
	if (Key.IsGamepadKey())//check if the updated key is from pc or gamepad
	{
		bIsGamepad=true;
		UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::BeginPlay->GamePad"));
	}
	else// if (Key.IsMouseButton()||Key.IsKeyboardKey()) --> for now, default pc, gamepad
	{
		bIsGamepad=false;
		UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::BeginPlay->PC"));
		//same here
	}
	//setting is done
}
//----------------------------------------------------------------------------------------------------------------------
void AMyPlayerController::OnPossess(APawn* NewPawn)// this happens before Beginplay
{
	Super::OnPossess(NewPawn);
	UE_LOG(IMC_Log,Log,TEXT("Controller Possessed Pawn"));
	
	PossessedPawn=NewPawn;
	//set the owner to the imc bundles
	
	/*if (ACustomCharacter* Char=Cast<ACustomCharacter>(NewPawn))
	{
		UE_LOG(IMC_Log,Log,TEXT("Casting Pawn to ACustomCharacter Successful"));

		if (!Char)
		{
			UE_LOG(IMC_Log,Error,TEXT("casted Owner Invalid"));
		}
		UE_LOG(IMC_Log,Log,TEXT("casted Owner valid"));
		
		
		Movement_IMCBundle.FunctionOwner=Char;
		World_Interaction_IMCBundle.FunctionOwner=Char;
		UI_Interaction_IMCBundle.FunctionOwner=this;
		Menu_IMCBundle.FunctionOwner=this;

		for (FIMC_Bundle& Custom_B: Custom_IMCBundles)
		{
			Custom_B.FunctionOwner=Char;
		};
	}
	else
	{
		UE_LOG(IMC_Log,Error,TEXT("Owner Casting Failed"));
	}*/
}

//=== IMC Management ===//----------------------------------------------------------------------------------------------

void AMyPlayerController::Add_MappingContext_By_IMC_B(const FIMC_Bundle& IMC_B)
{
	if (!Subsystem)
	{
		UE_LOG(IMC_Log,Error, TEXT("Invalid Subsystem detected while add mapping context by imcb"))
		return;
	}

	
	if (!IMC_B.GP_IMC.IMC||!IMC_B.PC_IMC.IMC)
	{
		UE_LOG(IMC_Log,Warning,TEXT("Invalid IMC from PC or GP, Nothing to Add"));
		return;
	}

	if (IMC_B.IMC_B_Type==EIMC_B_Type::Custom)
	{
		for (const FIMC_Bundle& Current_CustomIMC_B : Custom_IMCBundles)
		{
			if (Current_CustomIMC_B.IMC_B_Type != EIMC_B_Type::Custom) continue;
			if (Current_CustomIMC_B.GP_IMC.IMC != IMC_B.GP_IMC.IMC) continue;
			if (Current_CustomIMC_B.PC_IMC.IMC != IMC_B.PC_IMC.IMC) continue;

			UE_LOG(IMC_Log,Error,TEXT("Already Existing Custom IMC_B"));
			return;
		}
		//==== duplication check done ===//

		Custom_IMCBundles.Add(IMC_B);
		UE_LOG(IMC_Log,Log,TEXT("Adding new Custom IMC_B"));
	}
	
	Subsystem->AddMappingContext(IMC_B.GP_IMC.IMC, IMC_B.LayerPriority);
	Subsystem->AddMappingContext(IMC_B.PC_IMC.IMC, IMC_B.LayerPriority);

	UE_LOG(IMC_Log,Log,TEXT("MappingContext Added for %d"), IMC_B.IMC_B_Type);
	//enum cannot be a string --> think and treat them as int
}

void AMyPlayerController::RemoveBundle(const FIMC_Bundle& IMC_B)
{
	/*if (!IMC_B.GP_IMC.IMC||!IMC_B.PC_IMC.IMC)
	{
		UE_LOG(IMC_Log,Warning,TEXT("Invalid IMC from PC or GP, Nothing to remove"));
		return;
	}*/// ---> just remove it
	
	Subsystem->RemoveMappingContext(IMC_B.GP_IMC.IMC);
	Subsystem->RemoveMappingContext(IMC_B.PC_IMC.IMC);
}

bool AMyPlayerController::SetIMC_B_By_Type(const FIMC_Bundle& IMC_B, const EIMC_B_Type Type)
{
	if (IMC_B.IMC_B_Type != Type)
	{
		UE_LOG(IMC_Log,Error,TEXT("Invalid IMC Type / Type Not Matching"));
		return false;
	}
	if (IMC_B.IMC_B_Type==EIMC_B_Type::None)
	{
		UE_LOG(IMC_Log,Error,TEXT("Invalid IMC Type / Type:None Detected"));
		return false;
	}

	switch (Type)
	{
	case EIMC_B_Type::CharacterMovement:
		Movement_IMCBundle=IMC_B;
		break;
	case EIMC_B_Type::WorldInteraction:
		World_Interaction_IMCBundle=IMC_B;
		break;
	case EIMC_B_Type::UIInteraction:
		UI_Interaction_IMCBundle=IMC_B;
		break;
	case EIMC_B_Type::CameraInteraction:// added for camera
		Camera_IMCBundle=IMC_B;
		break;
	case EIMC_B_Type::MenuInteraction:
		Menu_IMCBundle=IMC_B;
		break;
	case EIMC_B_Type::Custom:
		Custom_IMCBundles.Add(IMC_B);// add to the array of custom imcbundles
		break;
		
	default:
		UE_LOG(IMC_Log,Error,TEXT("Invalid IMC Type"));
		return false;
	}

	//setting completed
	UE_LOG(IMC_Log,Log,TEXT("Setting Completed"));
	return true;
}

void AMyPlayerController::Bind_IMC_B_Actions(const FIMC_Bundle IMC_B) const
{
	if (!IMC_B.FunctionOwner)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> Invalid IMC Owner"));
		return;
	}

	UEnhancedInputComponent* EnhancedInput_Comp=Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput_Comp)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> Invalid EnhancedInput_Comp"));
		return;
	}
	
	IMC_B.BindAllActions(EnhancedInput_Comp);
}


bool AMyPlayerController::ValidCheck_IMC_B(const FIMC_Bundle& IMC_B) const
{
	bool isvalid=true;
	
	//======= IMC_B Name Checking =====//
	if (IMC_B.IMC_B_Name==NAME_None)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->UnNamed IMC_B detected"));
		isvalid=false;
	}

	//===== GP IMC Module Checking =====//
	if (IMC_B.GP_IMC.IMC==nullptr)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Invalid GP IMC in %s"),*IMC_B.IMC_B_Name.ToString());
		isvalid=false;
	}
	if (IMC_B.GP_IMC.IA_Data.IsEmpty())
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->InputAction in GP IMC in %s is Empty"),*IMC_B.IMC_B_Name.ToString());
		isvalid=false;
	}

	//===== PC IMC Module Checking =====//
	if (IMC_B.PC_IMC.IMC==nullptr)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Invalid PC IMC in %s"),*IMC_B.IMC_B_Name.ToString());
		isvalid=false;
	}
	if (IMC_B.PC_IMC.IA_Data.IsEmpty())
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->InputAction in PC IMC in %s is Empty"),*IMC_B.IMC_B_Name.ToString());
		isvalid=false;
	}

	return isvalid;
}

void AMyPlayerController::ActivateUIManager()
{
	if (!UIManagerComp)
	{
		UE_LOG(UI_Management,Error,TEXT("AMyPlayerController::ActivateUIManager-> Invalid UIManagerComp"));
		return;
	}
	UIManagerComp->ActivateUIManager(this);
}

void AMyPlayerController::DeactivateUIManager()
{
	if (!UIManagerComp)
	{
		UE_LOG(UI_Management,Error,TEXT("AMyPlayerController::ActivateUIManager-> Invalid UIManagerComp"));
		return;
	}
	UIManagerComp->DeactivateUIManager();
}

void AMyPlayerController::AddMappingAndBindActions(const FIMC_Bundle& IMC_B)
{
	Add_MappingContext_By_IMC_B(IMC_B);
	Bind_IMC_B_Actions(IMC_B);
}

//===== Setting IMC_Bs ======//
// these are only for setting the member variable of this controller. these don't add mapping or binding action.
// Order: 1) set imc_b --> 2) add mapping --> 3) bind action
/*
void AMyPlayerController::SetMovementIMCBundles(const FIMC_Bundle& IMC_B)
{
	if (!ValidCheck_IMC_B(IMC_B)) return;
	if (IMC_B.IMC_B_Type!=EIMC_B_Type::CharacterMovement)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Incorrect Module Type detected. %s's type is not Movement type"), *IMC_B.IMC_B_Name.ToString());
		return;
	}

	SetIMC_B_By_Type(IMC_B,EIMC_B_Type::CharacterMovement);	

	Movement_IMCBundle=IMC_B;
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> %s's Movement IMC is Settled successfully"),*IMC_B.IMC_B_Name.ToString());
}
void AMyPlayerController::SetWorld_Interaction_IMCBundles(const FIMC_Bundle& IMC_B)
{
	if (!ValidCheck_IMC_B(IMC_B)) return;
	if (IMC_B.IMC_B_Type!=EIMC_B_Type::Movement_IMC)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Incorrect Module Type detected. %s's type is not W_Interaction type"), *IMC_B.IMC_B_Name.ToString());
		return;
	}

	World_Interaction_IMCBundle=IMC_B;
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> %s's W_Interaction IMC is Settled successfully"),*IMC_B.IMC_B_Name.ToString());
}
void AMyPlayerController::SetUIInteraction_IMCBundles(const FIMC_Bundle& IMC_B)
{
	if (!ValidCheck_IMC_B(IMC_B)) return;
	if (IMC_B.IMC_B_Type!=EIMC_B_Type::Movement_IMC)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Incorrect Module Type detected. %s's type is not UI_Interaction type"), *IMC_B.IMC_B_Name.ToString());
		return;
	}

	UI_Interaction_IMCBundle=IMC_B;
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> %s's UI_Interaction is Settled successfully"),*IMC_B.IMC_B_Name.ToString());
}
void AMyPlayerController::SetMenu_IMCBundles(const FIMC_Bundle& IMC_B)
{
	if (!ValidCheck_IMC_B(IMC_B)) return;
	if (IMC_B.IMC_B_Type!=EIMC_B_Type::Movement_IMC)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Incorrect Module Type detected. %s's type is not Menu type"), *IMC_B.IMC_B_Name.ToString());
		return;
	}

	Menu_IMCBundle=IMC_B;
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> %s's Menu IMC is Settled successfully"),*IMC_B.IMC_B_Name.ToString());
}
void AMyPlayerController::AddCustom_IMCBundle(const FIMC_Bundle& IMC_B)
{
	if (!ValidCheck_IMC_B(IMC_B)) return;
	if (IMC_B.IMC_B_Type!=EIMC_B_Type::Movement_IMC)
	{
		UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->Incorrect Module Type detected. %s's type is not Custom type"), *IMC_B.IMC_B_Name.ToString());
		return;
	}
	
	for (FIMC_Bundle& Custom_IMCB: Custom_IMCBundles)//for custom imc_b, duplication check is needed
	{
		if (Custom_IMCB.IMC_B_Name==IMC_B.IMC_B_Name)//name duplication
		{
			UE_LOG(IMC_Log,Error,TEXT("AMyPlayerController::Bind_IMC_B_Actions->same name (%s) detected."), *IMC_B.IMC_B_Name.ToString());
			return;
		}
	}

	Custom_IMCBundles.Add(IMC_B);
	UE_LOG(IMC_Log,Log,TEXT("AMyPlayerController::Bind_IMC_B_Actions-> %s's Custom IMC is added successfully"),*IMC_B.IMC_B_Name.ToString());
}
*/
