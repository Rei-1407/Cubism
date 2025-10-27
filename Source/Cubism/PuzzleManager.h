#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PuzzleManager.generated.h"

class ATargetSlotActor;
class AGrabbableActor;

UCLASS()
class CUBISM_API APuzzleManager : public AActor
{
	GENERATED_BODY()

public:
	APuzzleManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	TArray<ATargetSlotActor*> Slots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	TArray<AGrabbableActor*> Pieces;

	UFUNCTION(BlueprintCallable, Category = "Puzzle") bool CheckWin() const;
	UFUNCTION(BlueprintCallable, Category = "Puzzle") void ResetPuzzle() const;
};
