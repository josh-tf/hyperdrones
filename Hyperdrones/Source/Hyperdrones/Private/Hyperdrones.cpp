// Hyperdrones: the game's drone port and drone in six tiers and a Flux, and routes for the ports: many destinations for one drone,
// stock targets and departure rules. Design: docs/design.md; the numbers behind it: research/.
#include "Hyperdrones.h"
#include "HyperdronesHologram.h"
#include "HyperdronesTiers.h"
#include "HyperCosts.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Brushes/SlateImageBrush.h"
#include "Buildables/FGBuildableDroneStation.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Configuration/ConfigManager.h"
#include "Configuration/Properties/ConfigPropertyBool.h"
#include "Configuration/Properties/ConfigPropertySection.h"
#include "Configuration/Properties/WidgetExtension/CP_Section.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "FGDroneStationInfo.h"
#include "FGDroneSubsystem.h"
#include "FGDismantleInterface.h"
#include "FGDroneVehicle.h"
#include "FGInventoryComponent.h"
#include "FGPowerInfoComponent.h"
#include "FGResearchTree.h"
#include "Modules/ModuleManager.h"
#include "Net/UnrealNetwork.h"
#include "Resources/FGItemDescriptor.h"
#include "Subsystem/SubsystemActorManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogHyperdrones);

const FHyperdronesTier TierRows[HyperdronesTiers] = {
    // Cargo slots (the game's drone has 9), speed and docking against the game's, the port's MW (the game's draws 100).
    // Docking stops at 4: any faster and the landing looks like a glitch.
    {TEXT("Mk1"), 18, 1.5f, 1.5f, 150.f, FColor(40, 215, 255)},
    {TEXT("Mk2"), 27, 2.f, 2.f, 200.f, FColor(255, 170, 30)},
    {TEXT("Mk3"), 36, 3.f, 2.5f, 300.f, FColor(255, 50, 200)},
    {TEXT("Mk4"), 54, 4.f, 3.f, 450.f, FColor(70, 255, 90)},
    {TEXT("Mk5"), 72, 6.f, 3.5f, 650.f, FColor(255, 60, 45)},
    {TEXT("Mk6"), 90, 8.f, 4.f, 900.f, FColor(150, 90, 255)},
    {TEXT("Flux"), 180, 16.f, 4.f, 1800.f, FColor(255, 255, 255)},
};

namespace
{
constexpr int32 PortColumns = 9;
TMap<const UClass *, int32> PortTiers, DroneTiers; // filled at startup, read only after

UClass *Load(const FString &Asset) { return LoadClass<UObject>(nullptr, *FString::Printf(TEXT("/Hyperdrones/%s.%s_C"), *Asset, *Asset)); }
UClass *LoadResearch(int32 Tier) { return Load(FString(TEXT("Research_Hyperdrones")) + TierRows[Tier].Suffix); }
UClass *Vanilla(const TCHAR *Asset)
{
    return LoadClass<UObject>(nullptr, *FString::Printf(TEXT("/Game/FactoryGame/Buildable/Factory/DroneStation/%s.%s_C"), Asset, Asset));
}

// The game's fields are private: set by name, with no access transformers.
template <typename TProperty, typename TValue> void SetField(UObject *Object, const UClass *Owner, const TCHAR *Name, const TValue &Value)
{
    if (const TProperty *Property = FindFProperty<TProperty>(Owner, Name))
        Property->SetPropertyValue_InContainer(Object, Value);
    else
        UE_LOG(LogHyperdrones, Error, TEXT("%s has no %s: the game has changed"), *Owner->GetName(), Name);
}

float PowerUse = 1.f; // the power setting: SyncPower
/** A whole number of MW with the setting applied. Never 0: the game gives a building that draws exactly 0 no power info, and it would
 * go on running free once the setting is raised. So 1 kW at 0%, which every window shows as 0 MW. */
float ScaledMW(float MW) { return PowerUse > 0.f ? FMath::Max(1.f, float(FMath::RoundToInt(MW * PowerUse))) : .001f; }

TArray<FItemAmount> Items(std::initializer_list<TPair<const TCHAR *, int32>> List)
{
    TArray<FItemAmount> Result;
    for (const auto &[Name, Amount] : List)
        if (UClass *Item = LoadClass<UFGItemDescriptor>(nullptr, *FString::Printf(TEXT("/Game/FactoryGame/Resource/Parts/%s/Desc_%s.Desc_%s_C"), Name, Name, Name)))
            Result.Add(FItemAmount(Item, Amount));
        else
            UE_LOG(LogHyperdrones, Error, TEXT("No such item: %s; left out of a cost"), Name);
    return Result;
}

/** Filed beside the vanilla entry, with its icons where make-assets.py gave us none. */
void CopyMenu(UObject *Descriptor, const TCHAR *VanillaName)
{
    const UClass *From = Vanilla(VanillaName);
    if (!From)
        return;
    for (const TCHAR *Name : {TEXT("mCategory"), TEXT("mSubCategories"), TEXT("mMenuPriority"), TEXT("mSmallIcon"), TEXT("mPersistentBigIcon")})
        if (const FProperty *Property = UFGItemDescriptor::StaticClass()->FindPropertyByName(Name))
        {
            const FObjectPropertyBase *Icon = CastField<FObjectPropertyBase>(Property);
            if (!Icon || !Icon->GetObjectPropertyValue_InContainer(Descriptor))
                Property->CopyCompleteValue_InContainer(Descriptor, From->GetDefaultObject());
        }
}

void SetPort(UClass *Class, int32 Tier, UClass *Drone, const FText &Name, const FText &Description)
{
    const FHyperdronesTier &Row = TierRows[Tier];
    UObject *Port = Class->GetDefaultObject();
    const UClass *Owner = AFGBuildableDroneStation::StaticClass();
    SetField<FInt8Property>(Port, Owner, TEXT("mStorageSizeX"), int8(PortColumns));
    SetField<FInt8Property>(Port, Owner, TEXT("mStorageSizeY"), int8(FMath::DivideAndRoundUp(Row.Slots * 2, PortColumns)));
    SetField<FFloatProperty>(Port, Owner, TEXT("mPowerConsumption"), Row.MW);
    if (const FObjectPropertyBase *Property = FindFProperty<FObjectPropertyBase>(Owner, TEXT("mDroneClass")))
        Property->SetObjectPropertyValue_InContainer(Port, Drone);
    SetField<FSoftClassProperty>(Port, Owner, TEXT("mInteractWidgetSoftClass"), FSoftObjectPtr(FSoftObjectPath(UHyperdronesRouteWidget::StaticClass())));
    SetField<FTextProperty>(Port, Owner, TEXT("mDisplayName"), Name);
    SetField<FTextProperty>(Port, Owner, TEXT("mDescription"), Description);
    if (const auto *Hologram = FindFProperty<FClassProperty>(Owner, TEXT("mHologramClass")))
    {
        if (const UObject *Was = Hologram->GetObjectPropertyValue_InContainer(Port); Was == AFGFactoryHologram::StaticClass() || Was == AHyperdronesPortHologram::StaticClass())
            Hologram->SetObjectPropertyValue_InContainer(Port, AHyperdronesPortHologram::StaticClass());
        else
            UE_LOG(LogHyperdrones, Warning, TEXT("The port has the hologram %s: it can't be built over other tiers"), *GetNameSafe(Was));
    }
}

/** As much of From as Into has room for. */
void MoveAll(UFGInventoryComponent *From, UFGInventoryComponent *Into)
{
    FInventoryStack Stack;
    for (int32 Index = 0; From && Into && Index < From->GetSizeLinear(); ++Index)
        if (From->GetStackFromIndex(Index, Stack) && Stack.HasItems())
            if (const int32 Moved = Into->AddStack(Stack, true); Moved > 0)
                From->RemoveFromIndex(Index, Moved);
}

/** Server: a port built over Old, just before Old is dismantled. The game has moved its belts and power lines. What finds no room stays
 * in Old and comes back with its refund. */
void TakeOver(AFGBuildableDroneStation *Old, AFGBuildableDroneStation *New)
{
    UWorld *World = New->GetWorld();
    AFGDroneSubsystem *Drones = AFGDroneSubsystem::Get(World);
    New->EnsureInfoCreated();
    AFGDroneStationInfo *Was = Old->GetInfo(), *Is = New->GetInfo();
    if (!Was || !Is || !Drones)
        return;
    MoveAll(Old->GetInputInventory(), New->GetInputInventory());
    MoveAll(Old->GetOutputInventory(), New->GetOutputInventory());
    MoveAll(Old->GetFuelInventory(), New->GetFuelInventory());
    // Its drone may be anywhere, with a trip planned from the old port: a new one of the same kind starts afresh on the new pad.
    if (AFGDroneVehicle *Drone = Old->GetStationDrone())
    {
        const FTransform Pad(New->GetActorRotation(), New->GetDroneDockingLocation());
        auto *Next = World->SpawnActorDeferred<AFGDroneVehicle>(Drone->GetClass(), Pad, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Next->FinishSpawning(Pad);
        Next->SetCustomizationData_Native(Drone->GetCustomizationData_Native());
        // Cargo it was bringing home has arrived; what it was taking out goes back to where it came from.
        const bool bBringing = Drone->GetCurrentDestinationStation() == Old || (Drone->GetDockedStation() == Old && Old->GetItemTransferringStage() == EItemTransferringStage::ITS_UNLOAD);
        MoveAll(Drone->GetStorageInventory(), bBringing ? New->GetOutputInventory() : New->GetInputInventory());
        MoveAll(Drone->GetStorageInventory(), Next->GetStorageInventory());
        IFGDismantleInterface::Execute_Dismantle(Drone);
        New->SetStationDrone(Next);
        if (Next->GetHomeStation() != New)
            Next->SetHomeStation(New);
    }
    AFGDroneStationInfo *Paired = Was->GetPairedStation();
    if (Paired)
        Was->PairStation(nullptr);
    for (AFGDroneStationInfo *Each : TArray<AFGDroneStationInfo *>(Drones->GetAllStations()))
        if (IsValid(Each) && Each != Was && Each->GetPairedStation() == Was)
            Each->PairStation(Is);
    if (AHyperdronesSubsystem *Subsystem = HyperdronesStore(New))
    {
        Subsystem->Replace(Was, Is);
        if (Subsystem->Find(Is)) // its route picks the next stop
            Paired = nullptr;
    }
    if (Paired)
        Is->PairStation(Paired);
    Drones->SetStationName(Is, Was->GetBuildingTag_Implementation());
}

void SetDrone(UClass *Class, int32 Tier, const FText &Name, const FText &Description)
{
    const FHyperdronesTier &Row = TierRows[Tier];
    UObject *Drone = Class->GetDefaultObject();
    const AFGDroneVehicle *Game = Cast<AFGDroneVehicle>(Class->GetSuperClass()->GetDefaultObject());
    const UClass *Owner = AFGDroneVehicle::StaticClass();
    SetField<FIntProperty>(Drone, Owner, TEXT("mInventorySize"), Row.Slots);
    SetField<FFloatProperty>(Drone, Owner, TEXT("mDockingSequenceDuration"), Game->GetDockingSequenceDuration() / Row.Docking);
    SetField<FFloatProperty>(Drone, Owner, TEXT("mTakeoffSequenceDuration"), Game->GetTakeoffSequenceDuration() / Row.Docking);
    SetField<FTextProperty>(Drone, Owner, TEXT("mDisplayName"), Name);
    SetField<FTextProperty>(Drone, Owner, TEXT("mDescription"), Description);
    if (const FArrayProperty *Fuels = FindFProperty<FArrayProperty>(Owner, TEXT("mFuelTypes")))
    {
        TArray<FFGDroneFuelType> Fast = Game->GetDroneFuelTypes();
        for (FFGDroneFuelType &Fuel : Fast)
        {
            Fuel.FlightSpeed *= Row.Docking; // near ports: down to the pad and up from it
            Fuel.TravelSpeed *= Row.Speed;
            Fuel.ThrusterColor = Fuel.ThrusterEndColor = Row.Colour;
        }
        *Fuels->ContainerPtrToValuePtr<TArray<FFGDroneFuelType>>(Drone) = Fast;
    }
}

const TCHAR *const CostsKey = TEXT("Hyperdrones.Costs"); // session setting: HyperCosts.h
const TCHAR *const PowerKey = TEXT("Hyperdrones.Power"); // session setting, in %
/** The power setting's value in this world, on host and clients (HyperCosts.h, Sync). True when it has changed. */
bool SyncPower(const UWorld *World)
{
    const auto *Settings = World ? World->GetSubsystem<USessionSettingsManager>() : nullptr;
    const UFGUserSettingApplyType *Setting = Settings ? Settings->FindUserSetting(PowerKey) : nullptr;
    if (!Setting)
        return false;
    const FVariant Value = Setting->GetAppliedValue();
    const EVariantTypes Type = Value.GetType();
    const float Percent = Type == EVariantTypes::Float    ? Value.GetValue<float>()
                          : Type == EVariantTypes::Double ? float(Value.GetValue<double>())
                          : Type == EVariantTypes::Int32  ? float(Value.GetValue<int32>())
                                                          : 100.f;
    const float Use = FMath::Clamp(FMath::RoundToFloat(Percent), 0.f, 200.f) / 100.f;
    return Use != std::exchange(PowerUse, Use);
}
/** The ports' draw follows the setting: the build menu's and every new port's on the class, then the built ones and what they ask the grid for. */
void SetPower(UWorld *World)
{
    const auto Set = [](UObject *Port, int32 Tier) { SetField<FFloatProperty>(Port, AFGBuildableFactory::StaticClass(), TEXT("mPowerConsumption"), ScaledMW(TierRows[Tier].MW)); };
    for (const auto &[Class, Tier] : PortTiers)
        Set(Class->GetDefaultObject(), Tier);
    for (TActorIterator<AFGBuildableDroneStation> It(World); It; ++It)
        if (const int32 *Tier = PortTiers.Find(It->GetClass()))
        {
            Set(*It, *Tier);
            if (UFGPowerInfoComponent *Info = It->GetPowerInfo())
            {
                Info->SetMaximumTargetConsumption(It->GetProducingPowerConsumption());
                if (It->IsProducing()) // an idle one goes on asking for its idle draw
                    Info->SetTargetConsumption(It->GetProducingPowerConsumption());
            }
        }
}
void SetUp()
{
    // Unlocked in step with the other Hyper mods' tiers. ponytail: amounts are a first pass; balance once played.
    const TArray<FItemAmount> Research[HyperdronesTiers] = {
        Items({{TEXT("ModularFrameHeavy"), 50}, {TEXT("Computer"), 100}, {TEXT("AluminumPlate"), 200}, {TEXT("AluminumCasing"), 200}}),
        Items({{TEXT("ModularFrameFused"), 50}, {TEXT("ComputerSuper"), 50}, {TEXT("MotorLightweight"), 50}, {TEXT("SteelPipe"), 500}}),
        Items({{TEXT("FicsiteMesh"), 200}, {TEXT("TimeCrystal"), 100}, {TEXT("QuantumOscillator"), 50}}),
        Items({{TEXT("ModularFrameFused"), 50}, {TEXT("CoolingSystem"), 100}, {TEXT("ModularFrameLightweight"), 50}, {TEXT("SAMFluctuator"), 250}}),
        Items({{TEXT("DarkMatter"), 200}, {TEXT("PressureConversionCube"), 50}, {TEXT("TemporalProcessor"), 50}}),
        Items({{TEXT("SingularityCell"), 100}, {TEXT("TemporalProcessor"), 100}, {TEXT("QuantumOscillator"), 100}, {TEXT("ModularFrameFused"), 250}}),
        Items({{TEXT("SingularityCell"), 200}, {TEXT("TemporalProcessor"), 200}, {TEXT("DarkMatter"), 500}, {TEXT("QuantumOscillator"), 200}}),
    };
    const TArray<FItemAmount> PortCost[HyperdronesTiers] = {
        Items({{TEXT("ModularFrameHeavy"), 20}, {TEXT("Computer"), 20}, {TEXT("AluminumPlate"), 100}, {TEXT("AluminumCasing"), 100}}),
        Items({{TEXT("ModularFrameFused"), 10}, {TEXT("ComputerSuper"), 10}, {TEXT("MotorLightweight"), 10}, {TEXT("SteelPipe"), 200}}),
        Items({{TEXT("ModularFrameFused"), 20}, {TEXT("FicsiteMesh"), 50}, {TEXT("TimeCrystal"), 25}, {TEXT("QuantumOscillator"), 5}}),
        Items({{TEXT("ModularFrameFused"), 20}, {TEXT("CoolingSystem"), 10}, {TEXT("ModularFrameLightweight"), 10}, {TEXT("SAMFluctuator"), 50}}),
        Items({{TEXT("ModularFrameFused"), 25}, {TEXT("DarkMatter"), 50}, {TEXT("PressureConversionCube"), 10}, {TEXT("TemporalProcessor"), 5}}),
        Items({{TEXT("ModularFrameFused"), 50}, {TEXT("DarkMatter"), 100}, {TEXT("SingularityCell"), 10}, {TEXT("TemporalProcessor"), 10}, {TEXT("QuantumOscillator"), 10}}),
        Items({{TEXT("ModularFrameFused"), 50}, {TEXT("DarkMatter"), 200}, {TEXT("SingularityCell"), 20}, {TEXT("TemporalProcessor"), 20}, {TEXT("QuantumOscillator"), 20}}),
    };
    // The Early game choice of the costs setting (HyperCosts.h): no part from past Alclad.
    const TArray<FItemAmount> EarlyResearch[HyperdronesTiers] = {
        Items({{TEXT("ModularFrame"), 50}, {TEXT("Motor"), 50}, {TEXT("SteelPlate"), 200}}),
        Items({{TEXT("ModularFrame"), 100}, {TEXT("Motor"), 100}, {TEXT("SteelPlateReinforced"), 100}}),
        Items({{TEXT("ModularFrameHeavy"), 25}, {TEXT("Motor"), 100}, {TEXT("SteelPlateReinforced"), 200}}),
        Items({{TEXT("ModularFrameHeavy"), 50}, {TEXT("Computer"), 50}, {TEXT("Plastic"), 200}}),
        Items({{TEXT("ModularFrameHeavy"), 50}, {TEXT("Computer"), 100}, {TEXT("AluminumPlate"), 200}}),
        Items({{TEXT("ModularFrameHeavy"), 100}, {TEXT("Computer"), 100}, {TEXT("AluminumPlate"), 300}}),
        Items({{TEXT("ModularFrameHeavy"), 100}, {TEXT("Computer"), 200}, {TEXT("AluminumPlate"), 300}, {TEXT("AluminumCasing"), 300}}),
    };
    const TArray<FItemAmount> EarlyPort[HyperdronesTiers] = {
        Items({{TEXT("ModularFrame"), 20}, {TEXT("Motor"), 20}, {TEXT("SteelPlate"), 100}}),
        Items({{TEXT("ModularFrame"), 30}, {TEXT("Motor"), 30}, {TEXT("SteelPlateReinforced"), 60}}),
        Items({{TEXT("ModularFrameHeavy"), 10}, {TEXT("Motor"), 40}, {TEXT("SteelPlateReinforced"), 100}}),
        Items({{TEXT("ModularFrameHeavy"), 20}, {TEXT("Computer"), 20}, {TEXT("Plastic"), 100}}),
        Items({{TEXT("ModularFrameHeavy"), 30}, {TEXT("Computer"), 40}, {TEXT("AluminumPlate"), 100}}),
        Items({{TEXT("ModularFrameHeavy"), 40}, {TEXT("Computer"), 60}, {TEXT("AluminumPlate"), 200}}),
        Items({{TEXT("ModularFrameHeavy"), 60}, {TEXT("Computer"), 80}, {TEXT("AluminumPlate"), 200}, {TEXT("AluminumCasing"), 200}}),
    };
    const AFGDroneVehicle *Game = nullptr;
    if (const UClass *GameDrone = Vanilla(TEXT("BP_DroneTransport")))
        Game = Cast<AFGDroneVehicle>(GameDrone->GetDefaultObject());
    for (int32 Tier = 0; Tier < HyperdronesTiers; ++Tier)
    {
        const FHyperdronesTier &Row = TierRows[Tier];
        const FString Suffix = Row.Suffix;
        UClass *Port = Load(TEXT("Build_HyperDronePort") + Suffix), *PortDesc = Load(TEXT("Desc_HyperDronePort") + Suffix), *PortRecipe = Load(TEXT("Recipe_HyperDronePort") + Suffix);
        UClass *Drone = Load(TEXT("BP_HyperDrone") + Suffix), *DroneDesc = Load(TEXT("Desc_HyperDrone") + Suffix), *DroneRecipe = Load(TEXT("Recipe_HyperDrone") + Suffix);
        UClass *Node = LoadResearch(Tier);
        if (!Game || !Port || !PortDesc || !PortRecipe || !Drone || !DroneDesc || !DroneRecipe || !Node)
        {
            UE_LOG(LogHyperdrones, Error, TEXT("Could not load the %s port, drone or research; that tier cannot be built"), *Suffix);
            continue;
        }
        // Keep them loaded: an unreferenced Blueprint class is collected between worlds and comes back vanilla.
        for (UClass *Class : {Port, PortDesc, PortRecipe, Drone, DroneDesc, DroneRecipe, Node})
            Class->AddToRoot();
        PortTiers.Add(Port, Tier);
        DroneTiers.Add(Drone, Tier);
        const bool bFlux = Tier == HyperdronesTiers - 1;
        const FText Mark = FText::AsNumber(Tier + 1);
        const FText PortName = bFlux ? NSLOCTEXT("Hyperdrones", "PortFlux", "Hyper Drone Port Flux") : FText::Format(NSLOCTEXT("Hyperdrones", "Port", "Hyper Drone Port Mk.{0}"), Mark);
        const FText DroneName = bFlux ? NSLOCTEXT("Hyperdrones", "DroneFlux", "Hyperdrone Flux") : FText::Format(NSLOCTEXT("Hyperdrones", "Drone", "Hyperdrone Mk.{0}"), Mark);
        const FText PortInfo = FText::Format(
            NSLOCTEXT("Hyperdrones", "PortInfo", "Stores {0} stacks each way, two loads of a drone of its tier. Give its drone a route to as many ports as you like, vanilla ones included: in turn or where stock is lowest, with stock targets and a load to wait for."),
            FText::AsNumber(FMath::DivideAndRoundUp(Row.Slots * 2, PortColumns) * PortColumns));
        const FText DroneInfo = FText::Format(NSLOCTEXT("Hyperdrones", "DroneInfo", "Carries {0} stacks at {1} times the speed of the vanilla drone, and lands and takes off in {2} seconds. Uses the same fuel per trip. Place it on any drone port."),
                                              FText::AsNumber(Row.Slots), FText::AsNumber(Row.Speed),
                                              FText::AsNumber(FMath::RoundToInt((Game->GetDockingSequenceDuration() + Game->GetTakeoffSequenceDuration()) / Row.Docking)));
        SetPort(Port, Tier, Drone, PortName, PortInfo);
        SetDrone(Drone, Tier, DroneName, DroneInfo);
        TArray<FItemAmount> DroneCost = PortCost[Tier], EarlyDrone = EarlyPort[Tier]; // half a port's parts
        for (TArray<FItemAmount> *List : {&DroneCost, &EarlyDrone})
            for (FItemAmount &Cost : *List)
                Cost.Amount = FMath::DivideAndRoundUp(Cost.Amount, 2);
        HyperCosts::Add(PortRecipe, EarlyPort[Tier]);
        HyperCosts::Add(DroneRecipe, EarlyDrone);
        HyperCosts::Add(Node, EarlyResearch[Tier]);
        PortDesc->GetDefaultObject<UHyperdronesPortDescriptor>()->Setup(Port, PortName, PortInfo, .01f * (Tier + 1));
        DroneDesc->GetDefaultObject<UHyperdronesDroneDescriptor>()->Setup(Drone, DroneName, DroneInfo, .01f * (Tier + 1));
        PortRecipe->GetDefaultObject<UHyperdronesRecipe>()->Setup(PortDesc, PortCost[Tier]);
        DroneRecipe->GetDefaultObject<UHyperdronesRecipe>()->Setup(DroneDesc, DroneCost);
        Node->GetDefaultObject<UHyperdronesResearch>()->Setup(
            bFlux ? NSLOCTEXT("Hyperdrones", "ResearchFlux", "Hyperdrones Flux") : FText::Format(NSLOCTEXT("Hyperdrones", "Research", "Hyperdrones Mk.{0}"), Mark),
            FText::Format(NSLOCTEXT("Hyperdrones", "ResearchInfo", "Unlocks the {0} and the {1}: {2} stacks a trip at {3} times the vanilla speed."), PortName, DroneName, FText::AsNumber(Row.Slots),
                          FText::AsNumber(Row.Speed)),
            Research[Tier], UFGItemDescriptor::GetBigIcon(DroneDesc));
        if (auto *Unlock = Cast<UHyperdronesUnlock>(UFGSchematic::GetUnlocks(Node)[0]))
        {
            Unlock->Add(PortRecipe);
            Unlock->Add(DroneRecipe);
        }
    }
    UE_LOG(LogHyperdrones, Display, TEXT("%d Hyperdrone tiers set up"), PortTiers.Num());
}

// --- The Hyper tab -----------------------------------------------------------------------------------------------------

const TCHAR *const TabKey = TEXT("HyperTab");
/** The first of these that is loaded, so every installed Hyper mod lands in the same tab. The others don't know ours, so it is last. */
UClass *HyperTab()
{
    for (const TCHAR *Path : {TEXT("/Script/Hyperbelt.HyperbeltHyperCategory"), TEXT("/Script/Hyperpipes.HyperpipesHyperCategory"), TEXT("/Script/Hyperspawner.HyperspawnerHyperCategory"),
                              TEXT("/Script/Hyperdepot.HyperdepotHyperCategory"), TEXT("/Script/Hypermonitors.HypermonitorsHyperCategory")})
        if (UClass *Tab = FindObject<UClass>(nullptr, Path))
            return Tab;
    return UHyperdronesHyperCategory::StaticClass();
}
UConfigPropertyBool *TabSetting(const UGameInstance *Instance)
{
    auto *Manager = Instance ? Instance->GetSubsystem<UConfigManager>() : nullptr;
    auto *Root = Manager ? Manager->GetConfigurationRootSection(FConfigId{TEXT("Hyperdrones"), FString()}) : nullptr;
    auto *Found = Root ? Root->SectionProperties.Find(TabKey) : nullptr;
    return Found ? Cast<UConfigPropertyBool>(*Found) : nullptr;
}
/** Into the Hyper tab, or back beside the game's own. */
void PlaceAll(bool bInTab)
{
    const auto *Category = FindFProperty<FClassProperty>(UFGItemDescriptor::StaticClass(), TEXT("mCategory"));
    const auto *Sections = FindFProperty<FArrayProperty>(UFGItemDescriptor::StaticClass(), TEXT("mSubCategories"));
    if (!Category || !Sections)
    {
        UE_LOG(LogHyperdrones, Error, TEXT("Item descriptors have no category: the game has changed"));
        return;
    }
    for (const auto &[Ours, Games] : {TPair<const TCHAR *, const TCHAR *>(TEXT("Desc_HyperDronePort"), TEXT("Desc_DroneStation")), TPair<const TCHAR *, const TCHAR *>(TEXT("Desc_HyperDrone"), TEXT("Desc_DroneTransport"))})
        for (const FHyperdronesTier &Row : TierRows)
        {
            const UClass *Class = Load(FString(Ours) + Row.Suffix), *From = Vanilla(Games);
            if (!Class || !From)
                continue;
            UObject *Descriptor = Class->GetDefaultObject();
            Category->CopyCompleteValue_InContainer(Descriptor, From->GetDefaultObject());
            Sections->CopyCompleteValue_InContainer(Descriptor, From->GetDefaultObject());
            auto &In = *Sections->ContainerPtrToValuePtr<TArray<TSubclassOf<UFGCategory>>>(Descriptor);
            if (!In.IsEmpty() && In[0])
                UHyperdronesSubCategory::Place(bInTab, In[0]);
            In = {Descriptor->IsA<UHyperdronesPortDescriptor>() ? UHyperdronesPortSubCategory::StaticClass() : UHyperdronesSubCategory::StaticClass()};
            if (bInTab)
                Category->SetObjectPropertyValue_InContainer(Descriptor, HyperTab());
        }
}

// --- Routing (server) --------------------------------------------------------------------------------------------------

/** Items in an inventory, and how many of its slots they take up as full stacks. */
int32 Count(const UFGInventoryComponent *Inventory, float &Stacks)
{
    int32 Total = 0;
    Stacks = 0.f;
    FInventoryStack Stack;
    for (int32 Index = 0; Inventory && Index < Inventory->GetSizeLinear(); ++Index)
        if (Inventory->GetStackFromIndex(Index, Stack) && Stack.HasItems())
        {
            Total += Stack.NumItems;
            Stacks += float(Stack.NumItems) / FMath::Max(1, UFGItemDescriptor::GetStackSize(Stack.Item.GetItemClass()));
        }
    return Total;
}

/** Not one free slot: its stacks can add up to less than its size, and it still can't hold more kinds. */
bool IsFull(const UFGInventoryComponent *Inventory)
{
    for (int32 Index = 0; Inventory && Index < Inventory->GetSizeLinear(); ++Index)
        if (Inventory->IsIndexEmpty(Index))
            return false;
    return Inventory != nullptr;
}

/** A drone that brings its cargo to a port: on its way there, or loaded at home and about to leave. */
bool IsBringing(const AFGDroneVehicle &Drone, const AFGBuildableDroneStation *Port)
{
    const AFGBuildableDroneStation *Home = Drone.GetHomeStation();
    if (Home == Port)
        return false;
    if (Drone.GetCurrentDockingState().State != EDroneDockingState::DS_DOCKED)
        return Drone.GetCurrentDestinationStation() == Port;
    return Home && Home == Drone.GetDockedStation() && Home->GetInfo() && Home->GetInfo()->GetPairedStation() == Port->GetInfo() &&
           Home->GetItemTransferringStage() != EItemTransferringStage::ITS_UNLOAD;
}

/** How full a stop is against its target, with what is on its way: 1 or more needs nothing. Without a target it is its storage, and it
 *  needs nothing while Load (stacks) wouldn't fit: the game keeps a drone on the pad until all of it does. */
float Level(const FHyperdronesStop &Stop, const AFGDroneSubsystem *Drones, float Load)
{
    const AFGBuildableDroneStation *Port = Stop.Port->GetStation();
    if (!Port || !Port->GetOutputInventory())
        return 1.f;
    float Stacks = 0.f;
    int32 Total = Count(Port->GetOutputInventory(), Stacks);
    for (const AFGDroneVehicle *Drone : Drones->GetAllDrones())
        if (IsValid(Drone) && IsBringing(*Drone, Port))
        {
            float Aboard = 0.f;
            Total += Count(Drone->GetStorageInventory(), Aboard);
            Stacks += Aboard;
        }
    if (Stop.Keep > 0)
        return float(Total) / Stop.Keep;
    // Half a port is a full load of its own tier. A bigger drone's doesn't wait for more room than that, or the stop would run dry.
    const float Size = FMath::Max(1, Port->GetOutputInventory()->GetSizeLinear());
    return Size - Stacks < FMath::Min(Load, Size / 2.f) ? 1.f : Stacks / Size;
}

/** Where to go next. */
struct FNextTrip
{
    AFGDroneStationInfo *Stop = nullptr;
    bool bTakesLoad = false;                       // for the stop, not just a trip to pick up
    EHyperdronesWait Wait = EHyperdronesWait::Stock; // why there is no stop
};

/** The next stop that needs a trip and has a big enough load for it: HomeLoad, or what waits at the stop, both in stacks. A full port is always
 *  enough: it can be smaller than the drone. */
FNextTrip Next(const FHyperdronesRoute &Route, const AFGDroneSubsystem *Drones, float HomeLoad, bool bHomeFull, float LeastLoad, int32 Slots)
{
    const int32 Stops = Route.Stops.Num(), After = Route.Stops.IndexOfByPredicate([&](const FHyperdronesStop &Stop) { return Stop.Port == Route.Last; });
    FNextTrip Best;
    float Lowest = 1.f;
    for (int32 Step = 1; Step <= Stops; ++Step) // from the one after the last, so equal stock takes turns too
    {
        const FHyperdronesStop &Stop = Route.Stops[(After + Step) % Stops];
        const AFGBuildableDroneStation *Port = Stop.Port->GetStation();
        const float Stock = Stop.Cargo == EHyperdronesCargo::PickUp ? 1.f : Level(Stop, Drones, FMath::Min(HomeLoad, float(Slots)));
        // ponytail: drones already on their way to pick up are not counted, so two may go for one load; count them if that shows.
        float Waiting = 0.f;
        bool bStopFull = false;
        if (Port && Stop.Cargo != EHyperdronesCargo::DropOff)
        {
            Count(Port->GetInputInventory(), Waiting);
            bStopFull = IsFull(Port->GetInputInventory());
        }
        const float Now = FMath::Min(Stock, 1.f - Waiting / FMath::Max(1, Slots)); // a full load waiting is as urgent as an empty port
        if (Now >= 1.f)
            continue;
        if (!(Stock < 1.f && (bHomeFull || HomeLoad >= LeastLoad)) && !bStopFull && Waiting < LeastLoad)
        {
            if (!Best.Stop)
                Best.Wait = EHyperdronesWait::Load;
            continue;
        }
        if (Now >= Lowest)
            continue;
        Best = {Stop.Port, Stock < 1.f, EHyperdronesWait::None};
        if (Route.Order == EHyperdronesOrder::Turns)
            return Best;
        Lowest = Now;
    }
    return Best;
}

/** Moves what fits between a port and its docked drone. */
void TopUp(UFGInventoryComponent *From, UFGInventoryComponent *To)
{
    FInventoryStack Stack;
    for (int32 Index = 0; From && To && Index < From->GetSizeLinear(); ++Index)
        if (From->GetStackFromIndex(Index, Stack) && Stack.HasItems())
            if (const int32 Moved = To->AddStack(Stack, true); Moved > 0)
                From->RemoveFromIndex(Index, Moved);
}

// --- Animations (clients) ----------------------------------------------------------------------------------------------

/** The game's landing and takeoff montages run at its own pace: play them as much faster as the drone docks. */
void SetPace(const AActor *Actor, float Pace)
{
    TInlineComponentArray<USkeletalMeshComponent *> Meshes(Actor);
    for (const USkeletalMeshComponent *Mesh : Meshes)
        if (UAnimInstance *Animation = Mesh->GetAnimInstance())
            if (UAnimMontage *Montage = Animation->GetCurrentActiveMontage(); Montage && !FMath::IsNearlyEqual(Animation->Montage_GetPlayRate(Montage), Pace))
                Animation->Montage_SetPlayRate(Montage, Pace);
}

/** A bone's place in its mesh, in the pose the mesh was made in. */
FTransform RestingPlace(const FReferenceSkeleton &Skeleton, int32 Bone)
{
    FTransform Place = FTransform::Identity;
    for (; Bone != INDEX_NONE; Bone = Skeleton.GetParentIndex(Bone))
        Place = Place * Skeleton.GetRefBonePose()[Bone];
    return Place;
}

/** Bolts a tier's lights and engines onto its drone, once, each on the bone it moves with (scripts/make-models.py). Returns how many it wears. */
int32 AddParts(AFGDroneVehicle *Drone, int32 Tier)
{
    static const FName Ours(TEXT("HyperdronesParts"));
    USkeletalMeshComponent *Body = Drone->GetMesh();
    if (const int32 Worn = Drone->GetComponentsByTag(UStaticMeshComponent::StaticClass(), Ours).Num(); Worn > 0 || !Body || !Body->GetSkeletalMeshAsset())
        return Worn;
    const FReferenceSkeleton &Skeleton = Body->GetSkeletalMeshAsset()->GetRefSkeleton();
    int32 Count = 0;
    for (const TCHAR *Name : {TEXT("wing_l"), TEXT("wing_r"), TEXT("drone")})
    {
        // The lower tiers have none on the body.
        const FString Asset = FString::Printf(TEXT("SM_HyperDrone%s_%s"), TierRows[Tier].Suffix, Name);
        UStaticMesh *Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Hyperdrones/Models/%s.%s"), *Asset, *Asset), nullptr, LOAD_NoWarn | LOAD_Quiet);
        const int32 Bone = Skeleton.FindBoneIndex(Name);
        if (!Mesh || Bone == INDEX_NONE)
            continue;
        auto *Part = NewObject<UStaticMeshComponent>(Drone);
        Part->ComponentTags.Add(Ours);
        Part->SetStaticMesh(Mesh);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetupAttachment(Body, Name);
        Part->SetRelativeTransform(RestingPlace(Skeleton, Bone).Inverse());
        Part->RegisterComponent();
        ++Count;
    }
    return Count;
}
} // namespace

int32 HyperdronesTierOf(const AFGBuildableDroneStation *Port)
{
    const int32 *Tier = Port ? PortTiers.Find(Port->GetClass()) : nullptr;
    return Tier ? *Tier : INDEX_NONE;
}

#if HYPERDRONES_SELFTEST
#include "SelfTest.inl"
#endif

AHyperdronesSubsystem::AHyperdronesSubsystem()
{
    ReplicationPolicy = ESubsystemReplicationPolicy::SpawnOnServer_Replicate;
    PrimaryActorTick.bCanEverTick = true;
}

void AHyperdronesSubsystem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHyperdronesSubsystem, Routes);
}

void AHyperdronesSubsystem::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
        UE_LOG(LogHyperdrones, Display, TEXT("%d routes loaded"), Routes.Num());
#if HYPERDRONES_SELFTEST
    if (HasAuthority())
        FHyperdronesSelfTest::Start(this);
#endif
}

AFGBuildableDroneStation *AHyperdronesPortHologram::TargetOf(const FHitResult &Hit) const
{
    auto *Port = Cast<AFGBuildableDroneStation>(Hit.GetActor());
    return IsValid(Port) && Port->GetClass() != mBuildClass ? Port : nullptr;
}
void AHyperdronesPortHologram::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHyperdronesPortHologram, mUpgradeTarget);
}
bool AHyperdronesPortHologram::IsValidHitResult(const FHitResult &Hit) const { return TargetOf(Hit) || Super::IsValidHitResult(Hit); }
bool AHyperdronesPortHologram::TryUpgrade(const FHitResult &Hit)
{
    mUpgradeTarget = TargetOf(Hit);
    if (mUpgradeTarget)
        SetActorTransform(mUpgradeTarget->GetActorTransform());
    return mUpgradeTarget != nullptr;
}
AActor *AHyperdronesPortHologram::Construct(TArray<AActor *> &OutChildren, FNetConstructionID ConstructionID)
{
    AActor *Built = Super::Construct(OutChildren, ConstructionID);
    if (auto *Port = Cast<AFGBuildableDroneStation>(Built); Port && Port->HasAuthority() && IsValid(mUpgradeTarget))
        TakeOver(mUpgradeTarget, Port);
    return Built;
}

void AHyperdronesSubsystem::Replace(const AFGDroneStationInfo *Old, AFGDroneStationInfo *New)
{
    for (FHyperdronesRoute &Route : Routes)
    {
        for (FHyperdronesStop &Stop : Route.Stops)
            if (Stop.Port == Old)
                Stop.Port = New;
        if (Route.Last == Old)
            Route.Last = New;
        if (Route.Home != Old)
            continue;
        Route.Home = New;
        Route.bChosen = false;
        Route.HeldSince = -1.;
        SetLoading(Route);
    }
}

const FHyperdronesRoute *AHyperdronesSubsystem::Find(const AFGDroneStationInfo *Home) const
{
    return Routes.FindByPredicate([Home](const FHyperdronesRoute &Route) { return Route.Home == Home; });
}

void AHyperdronesSubsystem::SetRoute(FHyperdronesRoute Route)
{
    // From a client: only a Hyper port's route, and nothing out of range.
    if (!HasAuthority() || !IsValid(Route.Home) || HyperdronesTierOf(Route.Home->GetStation()) == INDEX_NONE)
        return;
    TArray<FHyperdronesStop> Stops;
    for (FHyperdronesStop &Stop : Route.Stops)
        if (IsValid(Stop.Port) && Stop.Port != Route.Home && Stops.Num() < FHyperdronesRoute::MaxStops &&
            !Stops.ContainsByPredicate([&](const FHyperdronesStop &Other) { return Other.Port == Stop.Port; }))
        {
            Stop.Keep = FMath::Clamp(Stop.Keep, 0, FHyperdronesRoute::MaxKeep);
            Stop.Cargo = Stop.Cargo <= EHyperdronesCargo::PickUp ? Stop.Cargo : EHyperdronesCargo::Both;
            Stops.Add(Stop);
        }
    Route.Stops = MoveTemp(Stops);
    Route.Order = Route.Order == EHyperdronesOrder::LowestStock ? EHyperdronesOrder::LowestStock : EHyperdronesOrder::Turns;
    Route.MinLoad = FMath::Clamp(Route.MinLoad, 0, 100);
    Route.LongestWait = FMath::Clamp(Route.LongestWait, 0, FHyperdronesRoute::MaxWait);
    Route.Wait = EHyperdronesWait::None;
    FHyperdronesRoute *Old = Routes.FindByPredicate([&](const FHyperdronesRoute &Each) { return Each.Home == Route.Home; });
    // Without stops the port is the game's again. A drone held at home needs somewhere to go.
    if (Route.Stops.IsEmpty())
    {
        if (Old && !Route.Home->GetPairedStation() && IsValid(Old->Last))
            Route.Home->PairStation(Old->Last);
        if (Old && Old->MayLoad)
            Old->MayLoad->store(true);
        Routes.RemoveAll([&](const FHyperdronesRoute &Each) { return Each.Home == Route.Home; });
        return;
    }
    if (Old)
    {
        Route.Last = Old->Last;
        Route.bChosen = Old->bChosen;
        Route.HeldSince = Old->HeldSince;
        Route.bTakesLoad = Old->bTakesLoad;
        Route.MayLoad = Old->MayLoad;
        Route.Filtered = Old->Filtered;
        *Old = MoveTemp(Route);
        SetLoading(*Old);
    }
    else
        SetLoading(Routes.Add_GetRef(MoveTemp(Route)));
}

void AHyperdronesSubsystem::SetLoading(FHyperdronesRoute &Route)
{
    const AFGBuildableDroneStation *Port = Route.Home->GetStation();
    AFGDroneVehicle *Drone = Port ? Port->GetStationDrone() : nullptr;
    if (!Drone || !Drone->GetStorageInventory())
        return;
    if (!Route.MayLoad)
        Route.MayLoad = MakeShared<std::atomic<bool>, ESPMode::ThreadSafe>(true);
    if (Route.Filtered != Drone)
    {
        // The game loads a docked drone by itself. Its cargo turning everything away is what stops that.
        Drone->GetStorageInventory()->mItemFilter.BindLambda([MayLoad = Route.MayLoad](TSubclassOf<UObject>, int32) { return MayLoad->load(); });
        Route.Filtered = Drone;
    }
    const AFGBuildableDroneStation *Docked = Drone->GetDockedStation();
    const FHyperdronesStop *Stop = Docked && Docked != Port ? Route.Stops.FindByPredicate([&](const FHyperdronesStop &Each) { return Each.Port == Docked->GetInfo(); }) : nullptr;
    Route.MayLoad->store(Docked == Port ? Route.bTakesLoad : !Stop || Stop->Cargo != EHyperdronesCargo::DropOff);
}

void AHyperdronesSubsystem::Run(FHyperdronesRoute &Route)
{
    AFGBuildableDroneStation *Port = Route.Home->GetStation();
    AFGDroneVehicle *Drone = Port ? Port->GetStationDrone() : nullptr;
    if (!Drone)
    {
        Route.Wait = EHyperdronesWait::None;
        Route.bChosen = false;
        Route.HeldSince = -1.;
        return;
    }
    // The next stop is chosen while the drone lands at home, or while it is held there with none. At any other time a change would
    // come too late, or send it home still loaded (research/routing-test.md).
    const EDroneDockingState State = Drone->GetCurrentDockingState().State;
    const bool bHome = Drone->GetDockedStation() == Port, bLanding = bHome && State == EDroneDockingState::DS_DOCKING;
    // Held with nowhere to go, the game keeps the port in its loading stage: only unloading has to finish first.
    const bool bHeld = bHome && State == EDroneDockingState::DS_DOCKED && !Route.Home->GetPairedStation() && Port->GetItemTransferringStage() != EItemTransferringStage::ITS_UNLOAD;
    if (!bHome || State == EDroneDockingState::DS_TAKEOFF)
        Route.bChosen = false;
    if (!(bLanding && !Route.bChosen) && !bHeld)
    {
        if (!bHome || Route.Home->GetPairedStation())
        {
            Route.Wait = EHyperdronesWait::None;
            Route.HeldSince = -1.;
        }
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    if (bHeld && Now < Route.NextLook) // about once a second, not all in one tick: many ports can be held for long
        return;
    Route.NextLook = Now + FMath::FRandRange(.8, 1.2);
    Route.bChosen = true;
    // While it lands, what is aboard is still to be unloaded here.
    float Waiting = 0.f, Aboard = 0.f;
    Count(Port->GetInputInventory(), Waiting);
    if (bHeld)
        Count(Drone->GetStorageInventory(), Aboard);
    const int32 Slots = Drone->GetDroneInventorySize();
    const bool bTimeUp = Route.LongestWait > 0 && Route.HeldSince >= 0. && Now - Route.HeldSince >= Route.LongestWait;
    const FNextTrip Trip = Next(Route, AFGDroneSubsystem::Get(GetWorld()), Waiting + Aboard, IsFull(Port->GetInputInventory()), bTimeUp ? 0.f : float(Route.MinLoad) * Slots / 100.f - .0001f, Slots);
    AFGDroneStationInfo *Stop = Trip.Stop;
    Route.Wait = Trip.Wait;
    if (Trip.Wait == EHyperdronesWait::Load && Route.HeldSince < 0.)
        Route.HeldSince = Now;
    // Another drone can't land while this one waits on the pad, and may bring what it waits for: make room with a trip without cargo.
    if (!Stop && bHeld && Port->HasDronesInQueue())
    {
        const int32 After = Route.Stops.IndexOfByPredicate([&](const FHyperdronesStop &Each) { return Each.Port == Route.Last; });
        Stop = Route.Stops[(After + 1) % Route.Stops.Num()].Port;
        Route.Wait = EHyperdronesWait::None;
    }
    Route.bTakesLoad = Stop && Trip.bTakesLoad;
    if (Stop)
    {
        SetLoading(Route);
        if (bHeld && Route.bTakesLoad)
            TopUp(Port->GetInputInventory(), Drone->GetStorageInventory());
        else if (bHeld) // loaded before it had this route: back to the port, as far as there is room
            TopUp(Drone->GetStorageInventory(), Port->GetInputInventory());
        if (Trip.Stop)
            Route.Last = Stop;
        Route.HeldSince = -1.;
    }
    if (Route.Home->GetPairedStation() != Stop)
        Route.Home->PairStation(Stop);
}

void AHyperdronesSubsystem::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (SyncPower(GetWorld()))
        SetPower(GetWorld());
    if (HasAuthority() && AFGDroneSubsystem::Get(GetWorld()))
    {
        Routes.RemoveAll([](FHyperdronesRoute &Route) {
            Route.Stops.RemoveAll([](const FHyperdronesStop &Stop) { return !IsValid(Stop.Port); });
            if (IsValid(Route.Home) && Route.Stops.Num())
                return false;
            if (Route.MayLoad) // its last stop was dismantled: the port is the game's again
                Route.MayLoad->store(true);
            return true;
        });
        for (FHyperdronesRoute &Route : Routes)
        {
            Run(Route);
            SetLoading(Route);
        }
    }
    if (GetNetMode() == NM_DedicatedServer)
        return;
    if (const AFGDroneSubsystem *Drones = AFGDroneSubsystem::Get(GetWorld()))
        for (AFGDroneVehicle *Drone : Drones->GetAllDrones())
            if (const int32 *Tier = IsValid(Drone) ? DroneTiers.Find(Drone->GetClass()) : nullptr)
            {
                AddParts(Drone, *Tier);
                SetPace(Drone, TierRows[*Tier].Docking);
                if (const AFGBuildableDroneStation *Port = Drone->GetDockedStation())
                    SetPace(Port, TierRows[*Tier].Docking);
            }
}

void UHyperdronesRemoteCallObject::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHyperdronesRemoteCallObject, mForceNetField_UHyperdronesRemoteCallObject);
}

void UHyperdronesRemoteCallObject::Server_SetRoute_Implementation(const FHyperdronesRoute &Route)
{
    if (auto *Subsystem = HyperdronesStore(this))
        Subsystem->SetRoute(Route);
}

AHyperdronesSubsystem *HyperdronesStore(const UObject *Context)
{
#if WITH_DEV_AUTOMATION_TESTS
    if (FHyperdronesWikiWorld::Store)
        return FHyperdronesWikiWorld::Store;
#endif
    UWorld *World = Context ? Context->GetWorld() : nullptr;
    auto *Manager = World ? World->GetSubsystem<USubsystemActorManager>() : nullptr;
    return Manager ? Manager->GetSubsystemActor<AHyperdronesSubsystem>() : nullptr;
}

// --- Assets ------------------------------------------------------------------------------------------------------------

void UHyperdronesPortDescriptor::Setup(UClass *Buildable, const FText &Name, const FText &Description, float Order)
{
    mBuildableClass = Buildable;
    mUseDisplayNameAndDescription = true;
    mDisplayName = Name;
    mDescription = Description;
    CopyMenu(this, TEXT("Desc_DroneStation"));
    mMenuPriority += Order;
}

void UHyperdronesDroneDescriptor::Setup(UClass *Vehicle, const FText &Name, const FText &Description, float Order)
{
    mVehicleClass = Vehicle;
    mUseDisplayNameAndDescription = true;
    mDisplayName = Name;
    mDescription = Description;
    CopyMenu(this, TEXT("Desc_DroneTransport"));
    mMenuPriority += Order;
}

UHyperdronesRecipe::UHyperdronesRecipe()
{
    mManufactoringDuration = 1;
    mProducedIn.Add(TSoftClassPtr<UObject>(FSoftObjectPath(TEXT("/Game/FactoryGame/Equipment/BuildGun/BP_BuildGun.BP_BuildGun_C"))));
}

UHyperdronesResearch::UHyperdronesResearch()
{
    mType = ESchematicType::EST_MAM;
    mTimeToComplete = 3.f;
    mUnlocks.Add(CreateDefaultSubobject<UHyperdronesUnlock>(TEXT("Recipes")));
}

void UHyperdronesResearch::Setup(const FText &Name, const FText &Description, const TArray<FItemAmount> &Cost, UTexture2D *Icon)
{
    mDisplayName = Name;
    mDescription = Description;
    mCost = Cost;
    mSmallSchematicIcon = Icon;
    mSchematicIcon.SetResourceObject(Icon);
    mSchematicIcon.ImageSize = FVector2D(256.f, 256.f);
}

UHyperdronesHyperCategory::UHyperdronesHyperCategory()
{
    mDisplayName = NSLOCTEXT("Hyperdrones", "HyperTab", "Hyper");
    mMenuPriority = 3.5f; // between Logistics (3) and Organization (4), as the other mods'
    if (auto *Texture = LoadObject<UTexture2D>(nullptr, TEXT("/Hyperdrones/Icons/T_HyperCategory_128.T_HyperCategory_128"), nullptr, LOAD_NoWarn))
    {
        Texture->AddToRoot(); // the garbage collector doesn't follow class defaults
        mCategoryIcon = FSlateImageBrush(Texture, FVector2D(128, 128));
    }
}

UHyperdronesSubCategory::UHyperdronesSubCategory()
{
    mDisplayName = NSLOCTEXT("Hyperdrones", "Section", "Hyperdrones");
}
UHyperdronesPortSubCategory::UHyperdronesPortSubCategory()
{
    mDisplayName = NSLOCTEXT("Hyperdrones", "SectionPorts", "Hyper Drone Ports");
}
void UHyperdronesSubCategory::Place(bool bInTab, TSubclassOf<UFGCategory> Vanilla)
{
    // In the Hyper tab after Hypermachines' machines (20 on); inline a hair after the game's section.
    const float After = Vanilla.GetDefaultObject()->GetMenuPriorityFromInstance();
    GetMutableDefault<UHyperdronesPortSubCategory>()->mMenuPriority = bInTab ? 50.f : After + .01f;
    GetMutableDefault<UHyperdronesSubCategory>()->mMenuPriority = bInTab ? 51.f : After + .02f;
}

UHyperdronesConfig::UHyperdronesConfig()
{
    ConfigId = FConfigId{TEXT("Hyperdrones"), FString()};
    DisplayName = NSLOCTEXT("Hyperdrones", "ConfigName", "Hyperdrones");
    Description = NSLOCTEXT("Hyperdrones", "ConfigDescription", "Your own game's preferences; they change nothing for other players.");
    // As Hypermonitors: SML only draws its Blueprint property classes, and only saves what the section owns.
    static ConstructorHelpers::FClassFinder<UConfigPropertySection> SectionClass(TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertySection"));
    static ConstructorHelpers::FClassFinder<UConfigPropertyBool> BoolClass(TEXT("/SML/Interface/UI/Menu/Mods/ConfigProperties/BP_ConfigPropertyBool"));
    auto *Section = Cast<UConfigPropertySection>(CreateDefaultSubobject(TEXT("RootSection"), UConfigPropertySection::StaticClass(),
                                                                         SectionClass.Succeeded() ? SectionClass.Class.Get() : UConfigPropertySection::StaticClass(), true, false));
    if (auto *Layout = Cast<UCP_Section>(Section))
        Layout->WidgetType = ECP_SectionWidgetType::CPS_Vertical;
    auto *Tab = NewObject<UConfigPropertyBool>(Section, BoolClass.Succeeded() ? BoolClass.Class.Get() : UConfigPropertyBool::StaticClass(), TEXT("HyperTab"),
                                               Section->GetMaskedFlags(RF_PropagateToSubObjects));
    Tab->DisplayName = NSLOCTEXT("Hyperdrones", "HyperTabName", "Show in the Hyper build menu tab");
    Tab->Tooltip = NSLOCTEXT("Hyperdrones", "HyperTabTip",
                             "Off: ports and drones sit beside the game's own.\n\nOn: they move to their own Hyper tab, which the other Hyper mods share when installed.");
    Tab->DefaultValue = Tab->Value = false;
    Section->SectionProperties.Add(TabKey, Tab);
    RootSection = Section;
}

UHyperdronesGameInstanceModule::UHyperdronesGameInstanceModule()
{
    bRootModule = true;
    ModConfigurations.Add(UHyperdronesConfig::StaticClass());
    RemoteCallObjects.Add(UHyperdronesRemoteCallObject::StaticClass());
}

void UHyperdronesGameInstanceModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    if (Phase == ELifecyclePhase::CONSTRUCTION)
    {
        // Costs go on in this first phase, before ContentLib's recipe and schematic patches (its Blueprint module applies them in
        // this same phase, and SML runs C++ modules first). Any later and ours would overwrite them.
        SetUp();
    }
    if (Phase == ELifecyclePhase::INITIALIZATION)
    {
        SessionSettings.Add(HyperCosts::Create(this, CostsKey, UHyperdronesSettingsCategory::StaticClass(), 0.f,
            NSLOCTEXT("Hyperdrones", "CostsName", "Research and build costs"),
            NSLOCTEXT("Hyperdrones", "CostsTip", "What this mod's research and buildings cost in this save. Applies straight away.\n\nStandard: the normal costs.\n\nEarly game: "
                                "parts you can make much sooner.\n\nFree: no parts needed. Research is still done in order.\n\nDismantling gives "
                                "back what a building costs at the time, not what you paid."),
            {NSLOCTEXT("Hyperdrones", "CostsStandard", "Standard"), NSLOCTEXT("Hyperdrones", "CostsEarly", "Early game"), NSLOCTEXT("Hyperdrones", "CostsFree", "Free")}));
        auto *Power = NewObject<USMLSessionSetting>(this, TEXT("Power"));
        Power->StrId = PowerKey;
        Power->DisplayName = NSLOCTEXT("Hyperdrones", "PowerName", "Power use (%)");
        Power->ToolTip = NSLOCTEXT("Hyperdrones", "PowerTip", "How much power this mod's drone ports draw in this save, against their normal figures. Applies straight away, "
                                   "to every player.\n\nAt 0% they draw next to nothing, but still need a power line.");
        Power->WidgetsToCreate = {FSettingsWidgetLocationDescriptor(UHyperdronesSettingsCategory::StaticClass(), UHyperdronesSettingsCategory::StaticClass(), nullptr, 1.f)};
        Power->ApplyType = UFGUserSettingApplyType::StaticClass();
        auto *Slider = NewObject<UFGUserSetting_Slider>(Power);
        Slider->MinValue = Slider->MinDisplayValue = 0.f;
        Slider->MaxValue = Slider->MaxDisplayValue = 200.f;
        Slider->MaxFractionalDigits = 0;
        Slider->DefaultSliderValue = 100.f;
        Power->ValueSelector = Slider;
        SessionSettings.Add(Power);
    }
    Super::DispatchLifecycleEvent(Phase);
    if (Phase != ELifecyclePhase::POST_INITIALIZATION)
        return;
    // Every mod's tab class exists by now, so HyperTab() picks the same one in all of them.
    if (auto *Tab = TabSetting(GetGameInstance()))
        Tab->OnPropertyValueChanged.AddUniqueDynamic(this, &UHyperdronesGameInstanceModule::PlaceInMenu);
    PlaceInMenu();
}

void UHyperdronesGameInstanceModule::PlaceInMenu()
{
    const UConfigPropertyBool *Setting = TabSetting(GetGameInstance());
    const bool bInTab = Setting && Setting->Value;
    PlaceAll(bInTab);
    UE_LOG(LogHyperdrones, Display, TEXT("Build menu: %s (tab %s)"), bInTab ? TEXT("Hyper tab") : TEXT("inline"), *GetNameSafe(HyperTab()));
}

UHyperdronesWorldModule::UHyperdronesWorldModule()
{
    bRootModule = true;
    ModSubsystems.Add(AHyperdronesSubsystem::StaticClass());
}

void UHyperdronesWorldModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    if (Phase == ELifecyclePhase::CONSTRUCTION)
    {
        // Before SML registers this module's content: the MAM tree and its researches.
        if (UClass *Tree = Load(TEXT("ResearchTree_Hyperdrones")))
        {
            mResearchTrees.AddUnique(Tree);
            UObject *Defaults = Tree->GetDefaultObject();
            const UClass *Flux = Load(TEXT("Desc_HyperDroneFlux"));
            if (UTexture2D *TreeIcon = Flux ? UFGItemDescriptor::GetBigIcon(const_cast<UClass *>(Flux)) : nullptr)
                if (auto *Brush = FindFProperty<FStructProperty>(UFGResearchTree::StaticClass(), TEXT("mResearchTreeIcon")))
                {
                    FSlateBrush *Value = Brush->ContainerPtrToValuePtr<FSlateBrush>(Defaults);
                    Value->SetResourceObject(TreeIcon);
                    Value->ImageSize = FVector2D(256.f, 256.f);
                }
            const FText Name = NSLOCTEXT("Hyperdrones", "ResearchTree", "Hyperdrones");
            const FText Info = NSLOCTEXT("Hyperdrones", "ResearchTreeInfo", "Faster drones that carry more, and ports that send them to many places.");
            for (const TCHAR *Field : {TEXT("mDisplayName"), TEXT("mPreUnlockDisplayName")})
                SetField<FTextProperty>(Defaults, UFGResearchTree::StaticClass(), Field, Name);
            for (const TCHAR *Field : {TEXT("mPreUnlockDescription"), TEXT("mPostUnlockDescription")})
                SetField<FTextProperty>(Defaults, UFGResearchTree::StaticClass(), Field, Info);
        }
        else
            UE_LOG(LogHyperdrones, Error, TEXT("Could not load the Hyperdrones research tree; nothing can be unlocked"));
        for (int32 Tier = 0; Tier < HyperdronesTiers; ++Tier)
            if (UClass *Node = LoadResearch(Tier))
                mSchematics.AddUnique(Node);
    }
    Super::DispatchLifecycleEvent(Phase);
}

IMPLEMENT_MODULE(FDefaultGameModuleImpl, Hyperdrones)
