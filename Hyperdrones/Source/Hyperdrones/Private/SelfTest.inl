// In-game checks, compiled only into scripts/self-test.sh builds (HYPERDRONES_SELFTEST=1). On a fresh dedicated server, 15 s after the
// world starts: builds a port and drone of every tier and one rig per routing rule, flies them for 260 s and logs "SELFTEST pass/FAIL"
// lines, ending with "SELFTEST done". On a save made after that and loaded again it checks the routes and sizes came back and that
// drones still deliver, ending with "SELFTEST loaded" (~/scratch/hyperdrones-test/selftest.sh does both). Never ship it.
#include "FGBuildableSubsystem.h"
#include "FGCharacterPlayer.h"
#include "FGConstructDisqualifier.h"
#include "FGDismantleInterface.h"
#include "TimerManager.h"

struct FHyperdronesSelfTest
{
    using APort = AFGBuildableDroneStation;
    struct FRig
    {
        FString Name;
        TWeakObjectPtr<APort> Home;
        TWeakObjectPtr<AFGDroneVehicle> Drone;
        TArray<TWeakObjectPtr<APort>> Stops;
        TArray<double> Stock; // what each stop's port would hold, with its use taken off
        TArray<double> Use;   // items a second; -1: leave the port as it is
        TArray<int32> Visits;
        TArray<int32> Log; // the stops in the order landed at
        EHyperdronesCargo Cargo = EHyperdronesCargo::Both; // set after loading
        bool bFill = true;
        int32 State = -1, Firsts = 0;
        int64 Loaded = 0, Got = 0, Back = 0;
        bool bGive = false; // its first stop has wire to pick up
        double LeftAt = 0;
        float LeftWith = 0; // stacks aboard at the first takeoff from home, and when (s)
        int32 Leaves = 0;
        EHyperdronesWait Seen = EHyperdronesWait::None;
    };
    static inline TArray<FRig> Rigs;
    static inline FTimerHandle Timer;
    static inline double Began = 0, Last = 0;
    static inline TWeakObjectPtr<APort> Gone; // its stop is dismantled
    static inline TSharedPtr<std::atomic<bool>, ESPMode::ThreadSafe> GoneMayLoad;
    static inline APort *VanillaPort = nullptr; // the one stop that is the game's own port
    static inline bool bFilledLate = false, bDrained = false, bHeldFull = false;
    static inline UClass *Plate = nullptr, *Battery = nullptr, *Wire = nullptr; // sent from home, fuel, sent from stops
    static constexpr int32 Stack = 200; // Iron Plate

    static void Check(const FString &Name, bool bPass, const FString &Detail)
    {
        UE_LOG(LogHyperdrones, Display, TEXT("SELFTEST %s %s: %s"), bPass ? TEXT("pass") : TEXT("FAIL"), *Name, *Detail);
    }
    static void Fill(UFGInventoryComponent *Into, UClass *Item, int32 Slots = MAX_int32)
    {
        FInventoryStack Now;
        for (int32 Index = 0; Into && Index < FMath::Min(Slots, Into->GetSizeLinear()); ++Index)
            if (const int32 Room = Into->GetSlotSize(Index, Item) - (Into->GetStackFromIndex(Index, Now) ? Now.NumItems : 0); Room > 0)
                Into->AddStackToIndex(Index, FInventoryStack(Room, Item), true);
    }
    static APort *Port(UWorld *World, int32 Tier, const FVector &At)
    {
        UClass *Class = Tier < 0 ? Vanilla(TEXT("Build_DroneStation")) : Load(FString(TEXT("Build_HyperDronePort")) + TierRows[Tier].Suffix);
        const FTransform Where(At);
        auto *Result = Cast<APort>(AFGBuildableSubsystem::Get(World)->BeginSpawnBuildable(Class, Where));
        Result->FinishSpawning(Where);
        return Result;
    }
    /** A home port with a drone and its stops around it, 300 m away. */
    static FRig &Rig(UWorld *World, const TCHAR *Name, int32 Tier, int32 StopCount, TArray<double> Use, int32 StopTier = -2, int32 DroneTier = -2)
    {
        const int32 N = Rigs.Num();
        const FVector Middle((N % 5 - 2) * 120000., (N / 5 - 1) * 120000., 0.);
        FRig &R = Rigs.AddDefaulted_GetRef();
        R.Name = Name;
        R.Home = Port(World, Tier, Middle);
        for (int32 I = 0; I < StopCount; ++I)
            R.Stops.Add(Port(World, StopTier == -2 ? Tier : StopTier, Middle + FRotator(0, I * 120, 0).Vector() * 30000.));
        R.Use = Use;
        R.Stock.SetNumZeroed(StopCount);
        R.Visits.SetNumZeroed(StopCount);
        const FTransform Where(R.Home->GetActorRotation(), R.Home->GetDroneDockingLocation());
        UClass *Class = Load(FString(TEXT("BP_HyperDrone")) + TierRows[DroneTier == -2 ? Tier : DroneTier].Suffix);
        auto *Drone = World->SpawnActorDeferred<AFGDroneVehicle>(Class, Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        Drone->FinishSpawning(Where);
        R.Home->SetStationDrone(Drone);
        if (Drone->GetHomeStation() != R.Home.Get())
            Drone->SetHomeStation(R.Home.Get());
        R.Drone = Drone;
        return R;
    }
    /** Another rig's port as its stop. */
    static void Serve(FRig &R, APort *Stop)
    {
        R.Stops = {Stop};
        R.Stock.SetNumZeroed(1);
        R.Visits.SetNumZeroed(1);
    }
    static FRig &Named(const TCHAR *Name)
    {
        return *Rigs.FindByPredicate([Name](const FRig &R) { return R.Name == Name; });
    }
    static FHyperdronesRoute RouteOf(const FRig &R, TArray<int32> Keep = {})
    {
        FHyperdronesRoute Route;
        Route.Home = R.Home->GetInfo();
        for (int32 I = 0; I < R.Stops.Num(); ++I)
            Route.Stops.Add({R.Stops[I]->GetInfo(), Keep.IsValidIndex(I) ? Keep[I] : 0});
        return Route;
    }

    /** Asset built over Old as the build gun does it: the real hologram aimed at Old's side, then the same steps in the same order. */
    static AFGBuildable *BuildOver(AFGBuildable *Old, const FString &Asset, FString &Why)
    {
        UWorld *World = Old->GetWorld();
        FActorSpawnParameters Always;
        Always.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        UClass *Body = LoadClass<AFGCharacterPlayer>(nullptr, TEXT("/Game/FactoryGame/Character/Player/Char_Player.Char_Player_C"));
        const FTransform At = Old->GetActorTransform();
        auto *By = World->SpawnActor<AFGCharacterPlayer>(Body, At.GetLocation() + FVector(0, 0, 5000), FRotator::ZeroRotator, Always);
        AFGHologram *H = By ? AFGHologram::SpawnHologramFromRecipe(Load(TEXT("Recipe_") + Asset), By, At.GetLocation(), By) : nullptr;
        AFGBuildable *New = nullptr;
        if (H)
        {
            H->UpdateHologramPlacement(FHitResult(Old, Old->FindComponentByClass<UPrimitiveComponent>(), At.GetLocation() + FVector(0, 0, 100), FVector::ForwardVector));
            H->ValidatePlacementAndCost(By->GetInventory());
            TArray<TSubclassOf<UFGConstructDisqualifier>> Against;
            H->GetConstructDisqualifiers(Against);
            for (const TSubclassOf<UFGConstructDisqualifier> &Each : Against)
                if (!Each->GetName().Contains(TEXT("Unaffordable")) && !Each->GetName().Contains(TEXT("Initializing"))) // the test player carries nothing, and the hologram is a frame old
                    Why += Each->GetName() + TEXT(" ");
            if (H->GetUpgradedActor() == Old && Why.IsEmpty())
            {
                IFGDismantleInterface::Execute_PreUpgrade(Old);
                TArray<AActor *> Children;
                New = Cast<AFGBuildable>(H->Construct(Children, FNetConstructionID()));
                if (New)
                {
                    IFGDismantleInterface::Execute_Upgrade(Old, New);
                    IFGDismantleInterface::Execute_Dismantle(Old);
                }
            }
            else
                Why += FString::Printf(TEXT("%s aims at %s"), *H->GetClass()->GetName(), *GetNameSafe(H->GetUpgradedActor()));
            H->Destroy();
        }
        if (By)
            By->Destroy();
        return New && New->GetActorTransform().Equals(At, .1f) ? New : nullptr;
    }
    /** Both ends of a working route are built over in Mk.6, the drone on its way: the rig goes on with the new ports. */
    static void Swap(AHyperdronesSubsystem *Subsystem)
    {
        FRig &R = Named(TEXT("built over"));
        const auto All = [&R](const APort *Home) {
            int32 Total = R.Drone.IsValid() ? R.Drone->GetStorageInventory()->GetNumItems(Plate) : 0;
            for (const UFGInventoryComponent *Each : {Home->GetInputInventory(), Home->GetOutputInventory()})
                Total += Each->GetNumItems(Plate);
            return Total;
        };
        APort *Home = R.Home.Get(), *Stop = R.Stops[0].Get();
        AFGDroneSubsystem::Get(Subsystem->GetWorld())->SetStationName(Home->GetInfo(), TEXT("Old home"));
        AFGDroneSubsystem::Get(Subsystem->GetWorld())->SetStationName(Stop->GetInfo(), TEXT("Old stop"));
        const int32 Before = All(Home), Aboard = R.Drone->GetStorageInventory()->GetNumItems(Plate);
        const bool bAway = !R.Drone->GetDockedStation();
        FString Why;
        auto *NewStop = Cast<APort>(BuildOver(Stop, TEXT("HyperDronePortMk6"), Why));
        auto *NewHome = NewStop ? Cast<APort>(BuildOver(Home, TEXT("HyperDronePortMk6"), Why)) : nullptr;
        if (!NewHome || !NewHome->GetStationDrone())
            return Check(TEXT("ports built over"), false, Why);
        R.Home = NewHome, R.Stops[0] = NewStop, R.Drone = NewHome->GetStationDrone();
        R.State = -1;
        const FHyperdronesRoute *Route = Subsystem->Find(NewHome->GetInfo());
        const FString Names = NewHome->GetInfo()->GetBuildingTag_Implementation() + TEXT(", ") + NewStop->GetInfo()->GetBuildingTag_Implementation();
        int32 Routes = 0;
        for (const FHyperdronesRoute &Each : Subsystem->Routes)
            Routes += Each.Home == NewHome->GetInfo() || Each.Home == Home->GetInfo();
        Check(TEXT("ports built over"), Route && Routes == 1 && Route->Stops.Num() == 1 && Route->Stops[0].Port == NewStop->GetInfo() && Names == TEXT("Old home, Old stop") && All(NewHome) == Before,
              FString::Printf(TEXT("route %d, %d stops, names %s, plates %d of %d (%d aboard, away %d)"), Route != nullptr, Route ? Route->Stops.Num() : 0, *Names, All(NewHome), Before, Aboard, bAway));
        R.Loaded = R.Got = 0, R.Leaves = 0;
    }

    static void Start(AHyperdronesSubsystem *Subsystem)
    {
        Subsystem->GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Subsystem, [Subsystem] {
            Plate = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/IronPlate/Desc_IronPlate.Desc_IronPlate_C"));
            Battery = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/Battery/Desc_Battery.Desc_Battery_C"));
            Wire = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Resource/Parts/Wire/Desc_Wire.Desc_Wire_C"));
            Began = Last = Subsystem->GetWorld()->GetTimeSeconds();
            const bool bLoaded = Subsystem->Routes.Num() > 0;
            bLoaded ? Loaded(Subsystem) : Build(Subsystem);
            Subsystem->GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Subsystem, [Subsystem, bLoaded] { Poll(Subsystem, bLoaded); }), .05f, true);
        }), 15.f, false);
    }

    static void Build(AHyperdronesSubsystem *Subsystem)
    {
        UWorld *World = Subsystem->GetWorld();
        HyperCosts::Test(World, CostsKey, 3 * HyperdronesTiers, [](bool bPass, const FString &What) { Check(TEXT("costs setting"), bPass, What); });
        Rigs.Reset();
        Rigs.Reserve(32);
        for (int32 Tier = 0; Tier < HyperdronesTiers; ++Tier)
        {
            const FRig &R = Rig(World, TierRows[Tier].Suffix, Tier, 1, {1e9});
            Fill(R.Home->GetInputInventory(), Plate);
            Sizes(R, Tier);
            Parts(R, Tier);
            Subsystem->SetRoute(RouteOf(R));
        }
        {
            const FRig &R = Rig(World, TEXT("turns"), 6, 3, {1e9, 1e9, 1e9}); // Flux, for enough landings to come round again
            Fill(R.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(R));
        }
        {
            const FRig &R = Rig(World, TEXT("lowest"), 5, 3, {300, 30, 15});
            FHyperdronesRoute Route = RouteOf(R, {30000, 30000, 30000});
            Route.Order = EHyperdronesOrder::LowestStock;
            Subsystem->SetRoute(Route);
        }
        {
            const FRig &R = Rig(World, TEXT("full"), 5, 2, {-1, -1});
            Fill(R.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(R, {1000, 1000}));
        }
        for (const TCHAR *Name : {TEXT("load"), TEXT("wait")})
        {
            FRig &R = Rig(World, Name, 5, 1, {1e9});
            R.bFill = false;
            Fill(R.Home->GetInputInventory(), Plate, 10);
            FHyperdronesRoute Route = RouteOf(R);
            Route.MinLoad = 100;
            Route.LongestWait = R.Name == TEXT("wait") ? 10 : 0;
            Subsystem->SetRoute(Route);
        }
        {
            const FRig &R = Rig(World, TEXT("no route"), 5, 1, {1e9}); // paired by hand, as the game's window does
            Fill(R.Home->GetInputInventory(), Plate); // it leaves at once
            R.Home->GetInfo()->PairStation(R.Stops[0]->GetInfo());
        }
        {
            const FRig &R = Rig(World, TEXT("to vanilla"), 0, 1, {1e9}, -1);
            VanillaPort = R.Stops[0].Get();
            Fill(R.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(R));
        }

        // What a drone does at a stop, with plates at home and, but for the last, wire at the stop.
        const TPair<const TCHAR *, EHyperdronesCargo> Rules[] = {{TEXT("both"), EHyperdronesCargo::Both},
                                                                 {TEXT("drop off"), EHyperdronesCargo::DropOff},
                                                                 {TEXT("pick up"), EHyperdronesCargo::PickUp},
                                                                 {TEXT("nothing to pick up"), EHyperdronesCargo::PickUp}};
        for (const auto &[Name, Cargo] : Rules)
        {
            FRig &Each = Rig(World, Name, 5, 1, {1e9});
            Each.bGive = FCString::Strcmp(Name, TEXT("nothing to pick up")) != 0;
            Fill(Each.Home->GetInputInventory(), Plate);
            if (Each.bGive)
                Fill(Each.Stops[0]->GetInputInventory(), Wire);
            FHyperdronesRoute Route = RouteOf(Each);
            Route.Stops[0].Cargo = Cargo;
            Subsystem->SetRoute(Route);
        }

        // A drone held at home for a load, where another delivers.
        {
            FRig &Host = Rig(World, TEXT("visited"), 6, 1, {1e9});
            Host.bFill = false;
            FHyperdronesRoute Route = RouteOf(Host);
            Route.MinLoad = 100;
            Subsystem->SetRoute(Route);
            FRig &Guest = Rig(World, TEXT("visitor"), 6, 0, {1e9});
            Serve(Guest, Host.Home.Get());
            Fill(Guest.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(Guest));
        }
        // A full load is more than the port can hold.
        {
            const FRig &Small = Rig(World, TEXT("small port"), 0, 1, {1e9}, -2, 3);
            Fill(Small.Home->GetInputInventory(), Plate);
            FHyperdronesRoute Route = RouteOf(Small);
            Route.MinLoad = 100;
            Subsystem->SetRoute(Route);
        }
        // Nearly full is no room for a load: the other stop is served meanwhile.
        {
            const FRig &Slow = Rig(World, TEXT("no room"), 6, 2, {1, 1e9});
            Fill(Slow.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(Slow));
        }
        // Two ports, one shortage.
        {
            const FRig &One = Rig(World, TEXT("first"), 5, 1, {-1});
            FRig &Two = Rig(World, TEXT("second"), 5, 0, {-1});
            Serve(Two, One.Stops[0].Get());
            for (const FRig *Each : {&One, static_cast<const FRig *>(&Two)})
            {
                Fill(Each->Home->GetInputInventory(), Plate);
                Subsystem->SetRoute(RouteOf(*Each, {1000}));
            }
        }
        // Both its ports are built over on the way.
        {
            const FRig &Each = Rig(World, TEXT("built over"), 0, 1, {1e9});
            Fill(Each.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(Each));
        }
        // Its only stop is dismantled on the way.
        {
            const FRig &Each = Rig(World, TEXT("gone"), 5, 1, {1e9});
            Fill(Each.Home->GetInputInventory(), Plate);
            Subsystem->SetRoute(RouteOf(Each));
            Gone = Each.Home;
        }

        // What a client may send.
        const FRig &R = Rigs[7];
        FHyperdronesRoute Bad = RouteOf(R, {-5, 5, 5});
        Bad.Stops.Add(FHyperdronesStop(Bad.Stops[0])); // a copy: an array may not add its own element
        Bad.Stops.Add({R.Home->GetInfo(), 0});
        Bad.Stops.Add({nullptr, 0});
        Bad.MinLoad = 500;
        Bad.LongestWait = -1;
        Subsystem->SetRoute(Bad);
        const FHyperdronesRoute *Kept = Subsystem->Find(R.Home->GetInfo());
        Check(TEXT("bad route"), Kept && Kept->Stops.Num() == 3 && Kept->Stops[0].Keep == 0 && Kept->MinLoad == 100 && Kept->LongestWait == 0,
              FString::Printf(TEXT("%d stops kept, load %d"), Kept ? Kept->Stops.Num() : -1, Kept ? Kept->MinLoad : -1));
        Subsystem->SetRoute(RouteOf(R));
        const int32 Before = Subsystem->Routes.Num();
        FHyperdronesRoute Vanilla = RouteOf(R);
        Vanilla.Home = VanillaPort->GetInfo();
        Subsystem->SetRoute(Vanilla);
        Menu(Subsystem);
        Check(TEXT("vanilla home"), Subsystem->Routes.Num() == Before, TEXT("a vanilla port gets no route"));
        const FDroneDockingStateInfo &State = Rigs[0].Drone->GetCurrentDockingState();
        UE_LOG(LogHyperdrones, Display, TEXT("Self-test: %d rigs built; a new drone is in state %d, docked at home %d"), Rigs.Num(), int32(State.State),
               Rigs[0].Drone->GetDockedStation() == Rigs[0].Home.Get());
    }

    /** The Hyper tab setting: both kinds move there and back beside the game's, each in its own section after the game's. */
    static void Menu(const UObject *Context)
    {
        Check(TEXT("tab setting"), TabSetting(Context->GetWorld()->GetGameInstance()) != nullptr, TEXT("in the mod's settings"));
        for (const auto &[Ours, Games] : {TPair<const TCHAR *, const TCHAR *>(TEXT("Desc_HyperDronePortFlux"), TEXT("Desc_DroneStation")), TPair<const TCHAR *, const TCHAR *>(TEXT("Desc_HyperDroneMk1"), TEXT("Desc_DroneTransport"))})
        {
            UClass *Class = Load(Ours), *Game = Vanilla(Games);
            PlaceAll(true);
            const auto In = UFGItemDescriptor::GetCategory(Class);
            const auto SectionsOf = [](UClass *Of) {
                TArray<TSubclassOf<UFGCategory>> Out;
                UFGItemDescriptor::GetSubCategories(Of, Out);
                return Out;
            };
            const TArray<TSubclassOf<UFGCategory>> InSections = SectionsOf(Class), Own = {Class->IsChildOf<UHyperdronesPortDescriptor>() ? UHyperdronesPortSubCategory::StaticClass() : UHyperdronesSubCategory::StaticClass()};
            const float InTab = UFGCategory::GetMenuPriority(Own[0]);
            PlaceAll(false);
            const float After = UFGCategory::GetMenuPriority(Own[0]) - UFGCategory::GetMenuPriority(SectionsOf(Game)[0]);
            Check(FString(Ours) + TEXT(" menu"), In == HyperTab() && InSections == Own && InTab >= 50.f && After > 0.f && After < .1f &&
                      UFGItemDescriptor::GetCategory(Class) == UFGItemDescriptor::GetCategory(Game) && SectionsOf(Class) == Own,
                  FString::Printf(TEXT("tab %s, inline %s"), *GetNameSafe(In), *GetNameSafe(UFGItemDescriptor::GetCategory(Class))));
        }
    }
    static void Sizes(const FRig &R, int32 Tier)
    {
        const FHyperdronesTier &Row = TierRows[Tier];
        const int32 Slots = R.Drone->GetStorageInventory()->GetSizeLinear(), In = R.Home->GetInputInventory()->GetSizeLinear(), Out = R.Home->GetOutputInventory()->GetSizeLinear();
        const float Dock = R.Drone->GetDockingSequenceDuration() * Row.Docking, MW = R.Home->GetDefaultProducingPowerConsumption();
        Check(FString::Printf(TEXT("%s sizes"), Row.Suffix), Slots == Row.Slots && In >= Row.Slots * 2 && Out == In && FMath::IsNearlyEqual(Dock, 28.f, .1f) && FMath::IsNearlyEqual(MW, Row.MW),
              FString::Printf(TEXT("drone %d slots, port %d and %d, docking x%.1f = %.1f s, %.0f MW"), Slots, In, Out, Row.Docking, Dock, MW));
    }

    /**
     * Clients add the parts. The docked drone holds an animated pose, so its own points are the measure: where two of them sit on the
     * model (measured in Blender, Y flipped, not read from the skeleton), a part must carry to where the game has them now.
     */
    static void Parts(const FRig &R, int32 Tier)
    {
        const TMap<FName, TPair<FName, FVector>> Far = {{TEXT("wing_l"), {TEXT("Propeller_02_l"), FVector(-8, -581.2, -20)}},
                                                        {TEXT("wing_r"), {TEXT("Propeller_02_r"), FVector(-8, 581.2, -20)}},
                                                        {TEXT("drone"), {TEXT("lamp_l"), FVector(235.9, -93, -46.5)}}};
        const TMap<FName, FVector> Near = {{TEXT("wing_l"), FVector(.5, -129, 21.7)}, {TEXT("wing_r"), FVector(.5, 129, 21.7)}, {TEXT("drone"), FVector::ZeroVector}};
        const int32 Count = AddParts(R.Drone.Get(), Tier), Again = AddParts(R.Drone.Get(), Tier);
        const USkeletalMeshComponent *Body = R.Drone->GetMesh();
        double Off = 0.;
        for (const UActorComponent *Each : R.Drone->GetComponentsByTag(UStaticMeshComponent::StaticClass(), TEXT("HyperdronesParts")))
        {
            const FTransform Part = CastChecked<UStaticMeshComponent>(Each)->GetComponentTransform();
            const FName Bone = CastChecked<UStaticMeshComponent>(Each)->GetAttachSocketName();
            Off = FMath::Max3(Off, FVector::Dist(Part.TransformPosition(Near[Bone]), Body->GetSocketLocation(Bone)),
                              FVector::Dist(Part.TransformPosition(Far[Bone].Value), Body->GetSocketLocation(Far[Bone].Key)));
            Off = FMath::Max(Off, 1000. * (Part.GetScale3D() - FVector::OneVector).GetAbsMax());
        }
        Check(FString::Printf(TEXT("%s parts"), TierRows[Tier].Suffix), Count == (Tier < 3 ? 2 : 3) && Again == Count && Off < 1.,
              FString::Printf(TEXT("%d parts, off by %.2f cm; the docked drone's body is at %s in its mesh"), Count, Off,
                              *Body->GetComponentTransform().InverseTransformPosition(Body->GetSocketLocation(TEXT("drone"))).ToCompactString()));
    }

    static void Poll(AHyperdronesSubsystem *Subsystem, bool bLoaded)
    {
        const double Now = Subsystem->GetWorld()->GetTimeSeconds(), At = Now - Began;
        for (FRig &R : Rigs)
        {
            if (!R.Home.IsValid() || !R.Drone.IsValid())
                continue;
            if (R.bFill)
                Fill(R.Home->GetInputInventory(), Plate);
            Fill(R.Home->GetFuelInventory(), Battery);
            if (R.bGive)
                Fill(R.Stops[0]->GetInputInventory(), Wire);
            if (const int32 Brought = R.Home->GetOutputInventory()->GetNumItems(Wire))
            {
                R.Home->GetOutputInventory()->Remove(Wire, Brought);
                R.Back += Brought;
            }
            const FHyperdronesRoute *Route = Subsystem->Find(R.Home->GetInfo());
            if (Route && Route->Wait != EHyperdronesWait::None)
                R.Seen = Route->Wait;
            for (int32 I = 0; I < R.Stops.Num(); ++I)
                if (R.Use[I] >= 0)
                {
                    // Leaves in the port what a consumer at that rate would have left.
                    UFGInventoryComponent *Out = R.Stops[I]->GetOutputInventory();
                    const int32 Take = FMath::Min(Out->GetNumItems(Plate), FMath::FloorToInt32(FMath::Min(R.Use[I] * (Now - Last) + R.Stock[I], 1e9)));
                    R.Stock[I] = FMath::Min(R.Use[I] * (Now - Last) + R.Stock[I] - Take, 1e9); // carried over, only fractions while it has stock
                    if (Out->GetNumItems(Plate) == Take)
                        R.Stock[I] = 0;
                    if (Take > 0)
                        Out->Remove(Plate, Take);
                    R.Got += Take;
                }
            const int32 State = int32(R.Drone->GetCurrentDockingState().State);
            if (State == R.State)
                continue;
            R.State = State;
            const APort *Docked = R.Drone->GetDockedStation();
            const int32 Aboard = R.Drone->GetStorageInventory()->GetNumItems(Plate);
            if (State == 3 && Docked == R.Home.Get())
            {
                R.Loaded += Aboard;
                if (R.Leaves++ == 0)
                    R.LeftAt = At, R.LeftWith = float(Aboard) / Stack;
            }
            const int32 Stop = R.Stops.IndexOfByPredicate([Docked](const TWeakObjectPtr<APort> &Each) { return Each.Get() == Docked; });
            if (State == 1 && Stop >= 0)
            {
                ++R.Visits[Stop];
                R.Log.Add(Stop);
            }
        }
        Last = Now;
        if (bLoaded)
        {
            if (At > 150)
                ReportLoaded(Subsystem);
            return;
        }
        if (At > 30 && !bFilledLate)
        {
            bFilledLate = true;
            FRig &Load = Named(TEXT("load"));
            Check(TEXT("load held"), Load.Leaves == 0 && Load.Seen == EHyperdronesWait::Load, FString::Printf(TEXT("%d departures with 10 of 90 stacks"), Load.Leaves));
            Fill(Load.Home->GetInputInventory(), Plate);
            Swap(Subsystem);
            APort *Stop = Named(TEXT("gone")).Stops[0].Get();
            GoneMayLoad = Subsystem->Find(Gone->GetInfo())->MayLoad;
            Rigs.RemoveAll([](const FRig &R) { return R.Name == TEXT("gone"); });
            IFGDismantleInterface::Execute_Dismantle(Stop);
        }
        if (At > 150 && !bDrained)
        {
            bDrained = true;
            const bool bRoute = Gone.IsValid() && Subsystem->Find(Gone->GetInfo());
            Check(TEXT("stop dismantled"), Gone.IsValid() && !bRoute && GoneMayLoad->load(), FString::Printf(TEXT("home %d, still a route %d, may load %d"), Gone.IsValid(), bRoute, GoneMayLoad->load()));
            FRig &Full = Named(TEXT("full"));
            const FHyperdronesRoute *Route = Subsystem->Find(Full.Home->GetInfo());
            Check(TEXT("full held"), Full.Leaves == 2 && Route->Wait == EHyperdronesWait::Stock, FString::Printf(TEXT("%d departures for 2 stops, wait %d"), Full.Leaves, int32(Route->Wait)));
            Full.Stops[1]->GetOutputInventory()->Empty();
            const FRig &One = Named(TEXT("first")), &Two = Named(TEXT("second"));
            Check(TEXT("one shortage"), One.Leaves == 1 && Two.Leaves == 0 && Two.Seen == EHyperdronesWait::Stock, FString::Printf(TEXT("%d and %d departures from two ports (want 1 and 0)"), One.Leaves, Two.Leaves));
            FHyperdronesRoute None;
            None.Home = Two.Home->GetInfo();
            Subsystem->SetRoute(None);
            Rigs.RemoveAll([](const FRig &R) { return R.Name == TEXT("second"); });
        }
        if (At > 260)
            Report(Subsystem);
    }

    static FString Join(const TArray<int32> &Values)
    {
        return FString::JoinBy(Values, TEXT(" "), [](int32 Value) { return FString::FromInt(Value); });
    }

    /** The power setting: every built port, the build menu and the grid follow it, one built at 0% included, and all come back exactly. */
    static void Power(AHyperdronesSubsystem *Subsystem)
    {
        UWorld *World = Subsystem->GetWorld();
        TWeakObjectPtr<APort> New;
        for (const float Percent : {50.f, 200.f, 0.f, 100.f})
        {
            World->GetSubsystem<USessionSettingsManager>()->ForceSetOptionValue(PowerKey, Percent == 200.f ? FVariant(double(Percent)) : FVariant(Percent), World); // either number type
            Subsystem->Tick(0.f);
            if (Percent == 0.f)
                if (UClass *Class = LoadClass<APort>(nullptr, TEXT("/Hyperdrones/Build_HyperDronePortMk1.Build_HyperDronePortMk1_C")))
                {
                    const FTransform At(FVector(0, 0, 300000));
                    New = CastChecked<APort>(AFGBuildableSubsystem::Get(World)->BeginSpawnBuildable(Class, At));
                    New->FinishSpawning(At);
                }
            const auto Right = [Percent](const APort *Port, int32 Tier) {
                const float Now = Port->GetDefaultProducingPowerConsumption();
                return Percent == 0.f ? Now > 0.f && Now < .01f : Now == TierRows[Tier].MW * Percent / 100.f;
            };
            int32 Menu = 0, Ports = 0, Built = 0;
            for (const auto &[Class, Tier] : PortTiers)
                Menu += Right(GetDefault<APort>(const_cast<UClass *>(Class)), Tier);
            FString Wrong;
            for (TActorIterator<APort> It(World); It; ++It)
                if (const int32 *Tier = PortTiers.Find(It->GetClass()); Tier && !It->IsActorBeingDestroyed())
                {
                    const UFGPowerInfoComponent *Info = It->GetPowerInfo();
                    const float Full = It->GetProducingPowerConsumption();
                    const bool bRight = Right(*It, *Tier) && It->RunsOnPower() && Info && FMath::IsNearlyEqual(Info->GetMaximumTargetConsumption(), Full, Full * 1e-3f) &&
                                        (!It->IsProducing() || FMath::IsNearlyEqual(Info->GetTargetConsumption(), Full, Full * 1e-3f));
                    ++Ports, Built += bRight;
                    if (!bRight && Wrong.IsEmpty())
                        Wrong = FString::Printf(TEXT("; first wrong %s: %.3f MW, asks %.3f, most %.3f, producing %d"), *It->GetName(), Full, Info ? Info->GetTargetConsumption() : -1.f,
                                                Info ? Info->GetMaximumTargetConsumption() : -1.f, It->IsProducing());
                }
            Check(TEXT("power use"), Menu == HyperdronesTiers && Ports > HyperdronesTiers && Built == Ports,
                  FString::Printf(TEXT("%.0f%%: %d of %d tiers in the build menu, %d of %d built ports%s"), Percent, Menu, HyperdronesTiers, Built, Ports, *Wrong));
        }
        Check(TEXT("port built at 0%"), New.IsValid() && New->GetPowerInfo() && New->GetPowerInfo()->GetMaximumTargetConsumption() == TierRows[0].MW, TEXT("asks for its full power at 100%"));
        if (New.IsValid())
            New->Destroy();
    }

    static void Report(AHyperdronesSubsystem *Subsystem)
    {
        Subsystem->GetWorldTimerManager().ClearTimer(Timer);
        Power(Subsystem);
        for (int32 Index = 0; Index < Rigs.Num(); ++Index)
        {
            const FRig &R = Rigs[Index];
            const FString Seen = FString::Printf(TEXT("stops %s, %d departures, first at %.1f s with %.0f stacks, loaded %lld, delivered %lld, brought back %lld"), *Join(R.Log), R.Leaves, R.LeftAt, R.LeftWith, R.Loaded, R.Got, R.Back);
            bool bPass = false;
            if (R.Name == TEXT("turns"))
            {
                bPass = R.Log.Num() >= 4;
                for (int32 I = 1; I < R.Log.Num(); ++I)
                    bPass &= R.Log[I] == (R.Log[I - 1] + 1) % 3;
            }
            else if (R.Name == TEXT("lowest")) // the busiest most, and every one served
                bPass = R.Visits[0] > R.Visits[1] && R.Visits[1] > 0 && R.Visits[2] > 0;
            else if (R.Name == TEXT("full"))
                bPass = R.Leaves == 3 && R.Log.Num() == 3 && R.Log[2] == 1;
            else if (R.Name == TEXT("first"))
                bPass = R.Leaves == 1;
            else if (R.Name == TEXT("visited")) // it leaves the pad, with nothing
                bPass = R.Leaves > 0 && R.Loaded == 0 && R.Seen == EHyperdronesWait::Load;
            else if (R.Name == TEXT("small port"))
                bPass = R.Got > 0 && R.LeftWith >= R.Home->GetInputInventory()->GetSizeLinear();
            else if (R.Name == TEXT("built over")) // its own drone, on the new ports
                bPass = R.Got > 0 && R.Leaves > 1;
            else if (R.Name == TEXT("no room"))
                bPass = R.Visits[0] == 2 && R.Visits[1] > 2;
            else if (R.Name == TEXT("load"))
                bPass = R.Leaves > 0 && R.LeftAt >= 30 && R.LeftWith == 90;
            else if (R.Name == TEXT("wait"))
                bPass = R.Leaves > 0 && R.LeftAt >= 10 && R.LeftAt < 14 && R.LeftWith == 10;
            else if (R.Name == TEXT("pick up"))
                bPass = R.Leaves > 1 && R.Loaded == 0 && R.Got == 0;
            else if (R.Name == TEXT("nothing to pick up"))
                bPass = R.Leaves == 0 && R.Seen == EHyperdronesWait::Stock;
            else
                bPass = R.Got > 0 && R.LeftWith == R.Drone->GetDroneInventorySize();
            bPass &= (R.Back > 0) == (R.bGive && R.Name != TEXT("drop off"));
            // Nothing lost on the way: all that left arrived, or is still aboard on the way out.
            if (R.Use[0] == 1e9)
                bPass &= R.Loaded - R.Got == 0 || R.Loaded - R.Got == R.Drone->GetStorageInventory()->GetNumItems(Plate);
            Check(R.Name, bPass, Seen);
        }
        UE_LOG(LogHyperdrones, Display, TEXT("SELFTEST done"));
    }

    static void Loaded(AHyperdronesSubsystem *Subsystem)
    {
        const int32 Had = Rigs.Num() - 1; // all but "no route"
        Check(TEXT("routes loaded"), Subsystem->Routes.Num() == Had, FString::Printf(TEXT("%d of %d"), Subsystem->Routes.Num(), Had));
        Rigs.Reset();
        for (const FHyperdronesRoute &Route : Subsystem->Routes)
        {
            FRig &R = Rigs.AddDefaulted_GetRef();
            R.Home = Route.Home ? Route.Home->GetStation() : nullptr;
            R.Drone = R.Home.IsValid() ? R.Home->GetStationDrone() : nullptr;
            const int32 Tier = HyperdronesTierOf(R.Home.Get());
            R.Name = FString::Printf(TEXT("%s, %d stops, load %d"), Tier < 0 ? TEXT("?") : TierRows[Tier].Suffix, Route.Stops.Num(), Route.MinLoad);
            for (const FHyperdronesStop &Stop : Route.Stops)
                if (Stop.Port && Stop.Port->GetStation())
                    R.Stops.Add(Stop.Port->GetStation());
            R.Use.Init(1e9, R.Stops.Num());
            R.Stock.SetNumZeroed(R.Stops.Num());
            R.Visits.SetNumZeroed(R.Stops.Num());
            R.Cargo = Route.Stops[0].Cargo;
            R.bGive = R.Stops.Num() > 0 && R.Stops[0]->GetInputInventory()->GetNumItems(Wire) > 0;
            if (const int32 DroneTier = R.Drone.IsValid() ? DroneTiers.FindRef(R.Drone->GetClass()) : Tier; DroneTier != Tier) // "small port" and "built over"
                Check(R.Name, DroneTier > Tier ? Route.MinLoad == 100 : DroneTier == 0, TEXT("a drone of another tier than its port"));
            else if (R.Drone.IsValid())
                Sizes(R, Tier);
            else
                Check(R.Name, false, TEXT("no drone"));
        }
    }
    static void ReportLoaded(AHyperdronesSubsystem *Subsystem)
    {
        Subsystem->GetWorldTimerManager().ClearTimer(Timer);
        for (const FRig &R : Rigs)
        {
            const bool bPickUp = R.Cargo == EHyperdronesCargo::PickUp, bBack = R.bGive && R.Cargo != EHyperdronesCargo::DropOff;
            Check(R.Name, (R.Got > 0) != bPickUp && (R.Back > 0) == bBack,
                  FString::Printf(TEXT("after loading: cargo rule %d, stops %s, delivered %lld, brought back %lld"), int32(R.Cargo), *Join(R.Log), R.Got, R.Back));
        }
        UE_LOG(LogHyperdrones, Display, TEXT("SELFTEST loaded"));
    }
};
