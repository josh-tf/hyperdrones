#pragma once
#include "CoreMinimal.h"
#include "Buildables/FGBuildableDroneStation.h"
#include "Hologram/FGFactoryHologram.h"
#include "HyperdronesHologram.generated.h"

/** A Hyper port that can be built over the game's port or another tier, which it takes over from: name, links, route, contents, drone. */
UCLASS()
class HYPERDRONES_API AHyperdronesPortHologram : public AFGFactoryHologram
{
    GENERATED_BODY()
  public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    virtual bool IsValidHitResult(const FHitResult &Hit) const override;
    virtual bool TryUpgrade(const FHitResult &Hit) override;
    virtual AActor *Construct(TArray<AActor *> &OutChildren, FNetConstructionID ConstructionID) override;
    virtual AActor *GetUpgradedActor() const override { return mUpgradeTarget; }
    virtual bool CanNudgeHologram() const override { return !mUpgradeTarget && Super::CanNudgeHologram(); }

  private:
    AFGBuildableDroneStation *TargetOf(const FHitResult &Hit) const;
    /** CustomSerialization sends it to the server with the build, as the game's own holograms do theirs. */
    UPROPERTY(Replicated, CustomSerialization)
    TObjectPtr<AFGBuildableDroneStation> mUpgradeTarget;
};
