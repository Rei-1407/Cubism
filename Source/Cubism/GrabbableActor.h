#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrabbableActor.generated.h"

UCLASS()
class CUBISM_API AGrabbableActor : public AActor
{
    GENERATED_BODY()

public:
    AGrabbableActor();

    // ---- Components ----
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UStaticMeshComponent* Mesh;

    // ---- Puzzle data (giữ API cũ) ----
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
    FName PieceID = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle")
    FTransform StartTransform;

    // ---- Snap config ----
    // Khoảng “hít mặt” cho phép (cm). Bạn muốn ~2 cm.
    UPROPERTY(EditAnywhere, Category = "Snap")
    float FaceSnapGapCm = 2.f;

    UPROPERTY(EditAnywhere, Category = "Snap")
    bool bAlignRotationOnSnap = true;

    // Khi không bị cầm/dính thì lơ lửng (không gravity)
    UPROPERTY(EditAnywhere, Category = "Snap")
    bool bFloatWhenFree = true;

    // ---- Helpers (API cũ – vẫn giữ) ----
    UFUNCTION(BlueprintCallable, Category = "Puzzle") void ResetPiece();
    UFUNCTION(BlueprintCallable, Category = "Puzzle") void LockInPlace();
    // Alias: ReleasePiece sẽ gọi ReleaseAndSnap để bạn không phải sửa chỗ khác
    UFUNCTION(BlueprintCallable, Category = "Puzzle") void ReleasePiece();

    // ---- API cho tay (mới) ----
    UFUNCTION(BlueprintCallable, Category = "Grab") void GrabTo(USceneComponent* AttachTo, FName Socket = NAME_None);
    UFUNCTION(BlueprintCallable, Category = "Grab") void ReleaseAndSnap();

protected:
    virtual void BeginPlay() override;

private:
    // Tính vị trí/rotation để áp mặt với actor khác. Trả true nếu đủ gần.
    bool ComputeFaceSnapToOther(const AGrabbableActor* Other, FVector& OutPos, FRotator& OutRot) const;
    // Tìm lựa chọn snap tốt nhất quanh mình
    bool FindBestSnap(FVector& OutPos, FRotator& OutRot, AGrabbableActor*& OutOther) const;

    static float AxisHalf(const FBoxSphereBounds& B, int Axis)
    {
        return Axis == 0 ? B.BoxExtent.X : (Axis == 1 ? B.BoxExtent.Y : B.BoxExtent.Z);
    }
};
