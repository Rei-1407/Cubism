#include "PuzzleManager.h"
#include "TargetSlotActor.h"
#include "GrabbableActor.h"

APuzzleManager::APuzzleManager()
{
	PrimaryActorTick.bCanEverTick = false;
}

bool APuzzleManager::CheckWin() const
{
	for (const ATargetSlotActor* S : Slots)
	{
		if (S && !S->bFilled) return false;
	}
	return true;
}

void APuzzleManager::ResetPuzzle() const
{
	for (ATargetSlotActor* S : Slots)
	{
		if (S) S->bFilled = false;
	}
	for (AGrabbableActor* P : Pieces)
	{
		if (P) P->ResetPiece();
	}
}
