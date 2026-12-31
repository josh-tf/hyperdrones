#pragma once
#include "CoreMinimal.h"
#include "Configuration/ModConfiguration.h"
#include "FGBuildCategory.h"
#include "FGBuildSubCategory.h"
#include "FGRecipe.h"
#include "FGRemoteCallObject.h"
#include "FGSaveInterface.h"
#include "FGSchematic.h"
#include "Module/GameInstanceModule.h"
#include "Module/GameWorldModule.h"
#include "Resources/FGBuildingDescriptor.h"
#include "Resources/FGVehicleDescriptor.h"
#include "Subsystem/ModSubsystem.h"
#include "UI/FGInteractWidget.h"
#include "Unlocks/FGUnlockRecipe.h"
#include <atomic>
#include "Settings/FGUserSettingCategory.h"
#include "Hyperdrones.generated.h"

class AFGBuildableDroneStation;
class AFGDroneStationInfo;
class AFGDroneVehicle;

DECLARE_LOG_CATEGORY_EXTERN(LogHyperdrones, Log, All);

/** Heading of the per-save settings (pause menu > Mod Savegame Settings). */
UCLASS()
class HYPERDRONES_API UHyperdronesSettingsCategory : public UFGUserSettingCategory
{
    GENERATED_BODY()
  public:
    UHyperdronesSettingsCategory() { mDisplayName = NSLOCTEXT("Hyperdrones", "SettingsCategory", "Hyperdrones"); }
};

/** Build menu entries, recipes and researches: one Blueprint child per tier (scripts/make-assets.py), filled in at startup. */
UCLASS(Blueprintable)
class HYPERDRONES_API UHyperdronesPortDescriptor : public UFGBuildingDescriptor
{
    GENERATED_BODY()
  public:
    void Setup(UClass *Buildable, const FText &Name, const FText &Description, float Order);
};

UCLASS(Blueprintable)
class HYPERDRONES_API UHyperdronesDroneDescriptor : public UFGVehicleDescriptor
{
    GENERATED_BODY()
  public:
    void Setup(UClass *Vehicle, const FText &Name, const FText &Description, float Order);
};

UCLASS(Blueprintable)
class HYPERDRONES_API UHyperdronesRecipe : public UFGRecipe
{
    GENERATED_BODY()
  public:
    UHyperdronesRecipe();
    void Setup(TSubclassOf<UFGItemDescriptor> Descriptor, const TArray<FItemAmount> &Cost)
    {
        mProduct = {FItemAmount(Descriptor, 1)};
        mIngredients = Cost;
    }
};

UCLASS()
class HYPERDRONES_API UHyperdronesUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()
  public:
    void Add(TSubclassOf<UFGRecipe> Recipe) { mRecipes.AddUnique(Recipe); }
};

UCLASS(Blueprintable)
class HYPERDRONES_API UHyperdronesResearch : public UFGSchematic
{
    GENERATED_BODY()
  public:
    UHyperdronesResearch();
    void Setup(const FText &Name, const FText &Description, const TArray<FItemAmount> &Cost, UTexture2D *Icon);
};

/** The shared "Hyper" build menu tab. The other Hyper mods define the same one; all use the first one loaded, ours last. */
UCLASS()
class HYPERDRONES_API UHyperdronesHyperCategory : public UFGBuildCategory
{
    GENERATED_BODY()
  public:
    UHyperdronesHyperCategory();
};

/** The drones' section: after the ports', in the Hyper tab and after the game's Vehicles. */
UCLASS()
class HYPERDRONES_API UHyperdronesSubCategory : public UFGBuildSubCategory
{
    GENERATED_BODY()
  public:
    UHyperdronesSubCategory();
    /** Both sections into their Hyper tab order, or after Vanilla. */
    static void Place(bool bInTab, TSubclassOf<UFGCategory> Vanilla);
};
UCLASS()
class HYPERDRONES_API UHyperdronesPortSubCategory : public UHyperdronesSubCategory
{
    GENERATED_BODY()
  public:
    UHyperdronesPortSubCategory();
};

/** Client-side preferences (pause menu > Mods): where the build menu shows ports and drones. */
UCLASS()
class HYPERDRONES_API UHyperdronesConfig : public UModConfiguration
{
    GENERATED_BODY()
  public:
    UHyperdronesConfig();
};

UENUM()
enum class EHyperdronesOrder : uint8
{
    Turns,
    LowestStock,
};

/** What a route's drone is held at home for. */
UENUM()
enum class EHyperdronesWait : uint8
{
    None,
    Stock, // every stop has what it needs
    Load,  // not enough cargo yet
};

/** What the drone does at a stop. Both is the game's way: it unloads there, then takes back what the port sends. */
UENUM()
enum class EHyperdronesCargo : uint8
{
    Both,
    DropOff,
    PickUp,
};

USTRUCT()
struct FHyperdronesStop
{
    GENERATED_BODY()
    UPROPERTY(SaveGame)
    TObjectPtr<AFGDroneStationInfo> Port;
    /** Items to keep in that port, 0 for no target. */
    UPROPERTY(SaveGame)
    int32 Keep = 0;
    UPROPERTY(SaveGame)
    EHyperdronesCargo Cargo = EHyperdronesCargo::Both;
};

USTRUCT()
struct FHyperdronesRoute
{
    GENERATED_BODY()
    static constexpr int32 MaxStops = 32, MaxKeep = 1000000, MaxWait = 3600;

    UPROPERTY(SaveGame)
    TObjectPtr<AFGDroneStationInfo> Home;
    UPROPERTY(SaveGame)
    TArray<FHyperdronesStop> Stops;
    UPROPERTY(SaveGame)
    EHyperdronesOrder Order = EHyperdronesOrder::Turns;
    /** Percent of the drone's slots to fill before leaving, and the longest to wait for that in seconds (0: no limit). */
    UPROPERTY(SaveGame)
    int32 MinLoad = 0;
    UPROPERTY(SaveGame)
    int32 LongestWait = 0;

    /** The last stop sent to: turns go on after it. */
    UPROPERTY(SaveGame, NotReplicated)
    TObjectPtr<AFGDroneStationInfo> Last;
    UPROPERTY()
    EHyperdronesWait Wait = EHyperdronesWait::None;

    /** Server only: the trip chosen last takes the home port's cargo. Off for a trip that only picks up. */
    UPROPERTY(SaveGame, NotReplicated)
    bool bTakesLoad = false;
    /** Server only, not saved: whether the drone may load where it is docked, read by its cargo's filter on any thread; the drone it is on. */
    TSharedPtr<std::atomic<bool>, ESPMode::ThreadSafe> MayLoad;
    TWeakObjectPtr<AFGDroneVehicle> Filtered;
    /** Server only, not saved: the landing now under way has its destination; when the hold for a load began (-1: not held). */
    bool bChosen = false;
    double HeldSince = -1.;
    double NextLook = 0.; // when a held drone looks for a trip again
};

/** Keeps the routes (saved, and sent to clients for the window) and pairs each home port with its drone's next stop. */
UCLASS()
class HYPERDRONES_API AHyperdronesSubsystem : public AModSubsystem, public IFGSaveInterface
{
    GENERATED_BODY()
  public:
    AHyperdronesSubsystem();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual bool ShouldSave_Implementation() const override { return true; }

    const FHyperdronesRoute *Find(const AFGDroneStationInfo *Home) const;
    /** Server. Checks and keeps a route; one with no stops is dropped, and the port keeps its last destination. */
    void SetRoute(FHyperdronesRoute Route);
    /** Server. A port built over Old takes over its place in every route, and its own. */
    void Replace(const AFGDroneStationInfo *Old, AFGDroneStationInfo *New);

  private:
    friend struct FHyperdronesSelfTest;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FHyperdronesWikiCaptureTest;
#endif
    void Run(FHyperdronesRoute &Route);
    /** Lets the docked drone load, or not, by its route. */
    void SetLoading(FHyperdronesRoute &Route);
    UPROPERTY(SaveGame, Replicated)
    TArray<FHyperdronesRoute> Routes;
};

/** Carries a route from the window to the server. */
UCLASS(NotBlueprintable)
class HYPERDRONES_API UHyperdronesRemoteCallObject : public UFGRemoteCallObject
{
    GENERATED_BODY()
  public:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;
    UFUNCTION(Server, Reliable)
    void Server_SetRoute(const FHyperdronesRoute &Route);

  private:
    UPROPERTY(Replicated)
    bool mForceNetField_UHyperdronesRemoteCallObject = false;
};

UCLASS()
class HYPERDRONES_API UHyperdronesGameInstanceModule : public UGameInstanceModule
{
    GENERATED_BODY()
  public:
    UHyperdronesGameInstanceModule();
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;

  private:
    /** Applies the "Show in the Hyper tab" setting; bound to its change so the build menu follows at once. */
    UFUNCTION()
    void PlaceInMenu();
};

UCLASS()
class HYPERDRONES_API UHyperdronesWorldModule : public UGameWorldModule
{
    GENERATED_BODY()
  public:
    UHyperdronesWorldModule();
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};

/** A Hyper port's route: its stops, their order and stock targets, and when to leave. */
UCLASS()
class HYPERDRONES_API UHyperdronesRouteWidget : public UFGInteractWidget
{
    GENERATED_BODY()
  public:
    UHyperdronesRouteWidget(const FObjectInitializer &ObjectInitializer);
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry &Geometry, const FKeyEvent &Key) override;
    virtual FReply NativeOnKeyDown(const FGeometry &Geometry, const FKeyEvent &Key) override;
    virtual void OnEscapePressed_Implementation() override { Close(); }
    virtual void ReleaseSlateResources(bool ReleaseChildren) override;

  private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FHyperdronesWikiCaptureTest;
#endif
    /** Both lists anew: the stops in order, and the other ports the search leaves. */
    void Fill();
    FReply Save();
    FReply Close();
    FReply PortMenu();
    bool WaitsForFull() const;
    AFGDroneStationInfo *Home() const;
    UPROPERTY(Transient) // its ports can be dismantled while the window is open
    FHyperdronesRoute Edited;
    TSharedPtr<class SBox> ContentRoot;
    TSharedPtr<class SVerticalBox> StopList, PortList;
    TSharedPtr<class SEditableTextBox> SearchField, LoadField, WaitField;
    bool bClosing = false;
};
