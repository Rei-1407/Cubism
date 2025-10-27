#include "TargetSlotActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "GrabbableActor.h"

static float AngleBetween(const FVector& A, const FVector& B)
{
	const float Dot = FVector::DotProduct(A.GetSafeNormal(), B.GetSafeNormal());
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f)));
}

ATargetSlotActor::ATargetSlotActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	SnapPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SnapPoint"));
	SnapPoint->SetupAttachment(Root);

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->SetupAttachment(Root);
	CollisionBox->SetBoxExtent(FVector(10.f));
	CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionBox->SetCollisionResponseToAllChannels(ECR_Overlap);
}

bool ATargetSlotActor::TrySnap(AGrabbableActor* Piece)
{
	if (!Piece || bFilled) return false;
	if (TargetID != NAME_None && Piece->PieceID != TargetID) return false;

	const FVector SLoc = SnapPoint->GetComponentLocation();
	const FVector PLoc = Piece->GetActorLocation();
	if (FVector::Dist(SLoc, PLoc) > ToleranceDistance) return false;

	const FRotator SRot = SnapPoint->GetComponentRotation();
	const FRotator PRot = Piece->GetActorRotation();
	const float AngleF = AngleBetween(PRot.Vector(), SRot.Vector());
	const float AngleU = AngleBetween(PRot.RotateVector(FVector::UpVector), SRot.RotateVector(FVector::UpVector));
	if (AngleF > ToleranceAngle || AngleU > ToleranceAngle) return false;

	// Snap & lock
	Piece->AttachToComponent(SnapPoint, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Piece->SetActorLocationAndRotation(SLoc, SRot, false, nullptr, ETeleportType::TeleportPhysics);
	Piece->LockInPlace();

	bFilled = true;
	return true;
}
