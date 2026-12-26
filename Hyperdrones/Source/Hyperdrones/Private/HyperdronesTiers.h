#pragma once
#include "CoreMinimal.h"

class AFGBuildableDroneStation;
class AHyperdronesSubsystem;

/** One tier: its assets' suffix, a drone's cargo slots, its speed between ports and at them (docking and the way down to it) against the game's, the port's MW. */
struct FHyperdronesTier
{
    const TCHAR *Suffix;
    int32 Slots;
    float Speed, Docking, MW;
    FColor Colour; // its thrusters: the Hyper mods' colour for the tier
};
constexpr int32 HyperdronesTiers = 7;
extern const FHyperdronesTier TierRows[HyperdronesTiers];

/** INDEX_NONE for a vanilla port. */
int32 HyperdronesTierOf(const AFGBuildableDroneStation *Port);
AHyperdronesSubsystem *HyperdronesStore(const UObject *Context);
