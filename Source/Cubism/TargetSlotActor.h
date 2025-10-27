#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TargetSlotActor.generated.h"

class UBoxComponent;
class AGrabbableActor;

UCLASS()
class CUBISM_API ATargetSlotActor : public AActor
{
	GENERATED_BODY()

public:
	ATargetSlotActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SnapPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* CollisionBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	FName TargetID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	float ToleranceDistance = 5.f;   // cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
	float ToleranceAngle = 12.f;     // degrees

	UPROPERTY(BlueprintReadOnly, Category = "Puzzle")
	bool bFilled = false;

	// Thử gắn mảnh vào slot
	UFUNCTION(BlueprintCallable, Category = "Puzzle")
	bool TrySnap(AGrabbableActor* Piece);
};
