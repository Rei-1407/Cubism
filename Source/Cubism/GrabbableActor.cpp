#include "GrabbableActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"                // TActorIterator

AGrabbableActor::AGrabbableActor()
{
    PrimaryActorTick.bCanEverTick = false;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    SetRootComponent(Mesh);

    // Lơ lửng mặc định
    Mesh->SetSimulatePhysics(false);
    Mesh->SetEnableGravity(false);
    Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Mesh->SetCollisionResponseToAllChannels(ECR_Block);
    Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
    Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));

    Tags.Add(TEXT("Grabbable"));
}

void AGrabbableActor::BeginPlay()
{
    Super::BeginPlay();
    StartTransform = GetActorTransform();
    if (bFloatWhenFree) Mesh->SetEnableGravity(false);
}

/* ================== API cũ (giữ nguyên tên) ================== */

void AGrabbableActor::ResetPiece()
{
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    SetActorTransform(StartTransform);
    Mesh->SetSimulatePhysics(false);
    Mesh->SetEnableGravity(!bFloatWhenFree ? true : false);
}

void AGrabbableActor::LockInPlace()
{
    Mesh->SetSimulatePhysics(false);
    Mesh->SetEnableGravity(false);
}

void AGrabbableActor::ReleasePiece()
{
    // Alias sang phiên bản mới có snap
    ReleaseAndSnap();
}

/* ================== API mới cho tay ================== */

void AGrabbableActor::GrabTo(USceneComponent* AttachTo, FName Socket)
{
    if (!AttachTo || !Mesh) return;

    // Tách khỏi cụm nếu đang attach đâu đó
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

    Mesh->SetSimulatePhysics(false);
    Mesh->SetEnableGravity(false);

    const FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, true);
    AttachToComponent(AttachTo, Rules, Socket);
}

void AGrabbableActor::ReleaseAndSnap()
{
    UE_LOG(LogTemp, Warning, TEXT("ReleaseAndSnap called for %s"), *GetName());
    if (!Mesh) return;
    
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

    FVector SnapPos = GetActorLocation();          // init để tránh cảnh báo uninit
    FRotator SnapRot = GetActorRotation();
    AGrabbableActor* Other = nullptr;

    const bool bHas = FindBestSnap(SnapPos, SnapRot, Other);

    if (bHas)
    {
        FHitResult SweepHit;
        SetActorLocationAndRotation(SnapPos, SnapRot, /*bSweep=*/true, &SweepHit, ETeleportType::None);
        Mesh->SetSimulatePhysics(false);
        Mesh->SetEnableGravity(false);
        // (Tùy chọn) Attach vào Other nếu muốn kéo cả cụm:
        // if (Other) AttachToActor(Other, FAttachmentTransformRules(EAttachmentRule::KeepWorld, true));
    }
    else
    {
        // Không dính được: vẫn lơ lửng
        Mesh->SetSimulatePhysics(false);
        Mesh->SetEnableGravity(false);
    }
}

/* ================== SNAP CORE ================== */

bool AGrabbableActor::ComputeFaceSnapToOther(const AGrabbableActor* Other, FVector& OutPos, FRotator& OutRot) const
{
    if (!Other || !Mesh || !Other->Mesh) return false;

    const FBoxSphereBounds SelfB = Mesh->Bounds;        // world AABB
    const FBoxSphereBounds OtherB = Other->Mesh->Bounds; // world AABB

    const FVector C0 = GetActorLocation();
    const FVector C1 = Other->GetActorLocation();
    const FVector Delta = C0 - C1;
    const FVector AbsD = Delta.GetAbs();

    // Trục chi phối (0=X,1=Y,2=Z)
    int Axis = 0;
    if (AbsD.Y > AbsD.X && AbsD.Y >= AbsD.Z) Axis = 1;
    else if (AbsD.Z > AbsD.X && AbsD.Z > AbsD.Y) Axis = 2;

    const float SelfHalf = AxisHalf(SelfB, Axis);
    const float OtherHalf = AxisHalf(OtherB, Axis);
    const float TargetCenterGap = SelfHalf + OtherHalf;

    const float CurrentGap = (Axis == 0) ? AbsD.X : (Axis == 1 ? AbsD.Y : AbsD.Z);
    const float FaceToFaceGap = FMath::Abs(CurrentGap - TargetCenterGap);

    // Cho phép snap nếu hai mặt cách nhau <= ngưỡng (2 cm),
    // hoặc đang chồng lấn (CurrentGap < TargetCenterGap) trong giới hạn an toàn.
    if (FaceToFaceGap > FaceSnapGapCm && CurrentGap > TargetCenterGap + FaceSnapGapCm)
    {
        return false;
    }
    const float Sign = ((Axis == 0 ? Delta.X : Axis == 1 ? Delta.Y : Delta.Z) >= 0.f) ? 1.f : -1.f;
    FVector N = FVector::ZeroVector;
    if (Axis == 0)      N = FVector(Sign, 0, 0);
    else if (Axis == 1) N = FVector(0, Sign, 0);
    else              N = FVector(0, 0, Sign);

    OutPos = C1 + N * TargetCenterGap;
    OutRot = bAlignRotationOnSnap ? Other->GetActorRotation() : GetActorRotation();
    return true;
}

bool AGrabbableActor::FindBestSnap(FVector& OutPos, FRotator& OutRot, AGrabbableActor*& OutOther) const
{
    OutOther = nullptr;

    float BestDistSq = TNumericLimits<float>::Max();
    FVector BestPos = GetActorLocation();      // init để tránh C4701
    FRotator BestRot = GetActorRotation();

    for (TActorIterator<AGrabbableActor> It(GetWorld()); It; ++It)
    {
        AGrabbableActor* O = *It;
        if (O == this) continue;

        FVector P; FRotator R;
        if (ComputeFaceSnapToOther(O, P, R))
        {
            const float D = FVector::DistSquared(P, GetActorLocation());
            if (D < BestDistSq)
            {
                BestDistSq = D; BestPos = P; BestRot = R; OutOther = O;
            }
        }
    }

    if (!OutOther) return false;
    OutPos = BestPos; OutRot = BestRot;
    return true;
}
