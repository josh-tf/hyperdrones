"""The tiers and the generated assets' names, for make-assets.py and build.sh. The game-side half is TierRows in Hyperdrones.cpp."""
TIERS = ["Mk%d" % n for n in range(1, 7)] + ["Flux"]
VANILLA = "/Game/FactoryGame/Buildable/Factory/DroneStation/"


def assets():
    return [kind + tier for kind in ("Build_HyperDronePort", "Desc_HyperDronePort", "Recipe_HyperDronePort", "BP_HyperDrone", "Desc_HyperDrone",
                                     "Recipe_HyperDrone", "Research_Hyperdrones") for tier in TIERS] + ["ResearchTree_Hyperdrones"]


if __name__ == "__main__":
    print(" ".join(assets()))
