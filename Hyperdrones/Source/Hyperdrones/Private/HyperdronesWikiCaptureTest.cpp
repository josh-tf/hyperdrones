// Pictures of the real route window for the wiki (docs/wiki), drawn offscreen by Slate with made-up ports and stock.
// Does nothing without -WikiCapture=<folder>. The pictures come out with the gamma applied twice and a black margin; both go with
// magick in.png -trim +repage -set colorspace sRGB -colorspace RGB -set colorspace sRGB out.png
#if WITH_DEV_AUTOMATION_TESTS
#include "Buildables/FGBuildableDroneStation.h"
#include "Engine/TextureRenderTarget2D.h"
#include "FGDroneStationInfo.h"
#include "FGDroneSubsystem.h"
#include "FGDroneVehicle.h"
#include "Hyperdrones.h"
#include "HyperdronesTiers.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHyperdronesWikiCaptureTest, "Hyperdrones.Wiki.Capture", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHyperdronesWikiCaptureTest::RunTest(const FString &)
{
    FString Out;
    if (!FParse::Value(FCommandLine::Get(), TEXT("WikiCapture="), Out))
        return true;

    // The game's fields are private, and its setters do nothing in the editor project.
    const auto Refer = [](UObject *Of, const TCHAR *Name, UObject *To) {
        CastFieldChecked<FObjectPropertyBase>(Of->GetClass()->FindPropertyByName(Name))->SetObjectPropertyValue_InContainer(Of, To);
    };
    TArray<TStrongObjectPtr<AFGDroneStationInfo>> Ports;
    const auto Port = [&Ports](const TCHAR *Name, double Metres) {
        auto *Info = NewObject<AFGDroneStationInfo>(GetTransientPackage());
        *CastFieldChecked<FStrProperty>(Info->GetClass()->FindPropertyByName(TEXT("mBuildingTag")))->ContainerPtrToValuePtr<FString>(Info) = Name;
        *CastFieldChecked<FStructProperty>(Info->GetClass()->FindPropertyByName(TEXT("mStationLocation")))->ContainerPtrToValuePtr<FVector>(Info) = FVector(Metres * 100., 0., 0.);
        Ports.Emplace(Info);
        return Info;
    };
    auto *Home = GetMutableDefault<AFGBuildableDroneStation>();
    auto *Drones = GetMutableDefault<AFGDroneSubsystem>();
    auto *Store = GetMutableDefault<AHyperdronesSubsystem>();
    const auto Title = TGuardValue(Home->mDisplayName, FText::GetEmpty());
    const auto StoreSeam = TGuardValue(FHyperdronesWikiWorld::Store, Store);
    const auto DronesSeam = TGuardValue(FHyperdronesWikiWorld::Drones, Drones);
    auto &Listed = *CastFieldChecked<FArrayProperty>(Drones->GetClass()->FindPropertyByName(TEXT("mStations")))->ContainerPtrToValuePtr<TArray<TObjectPtr<AFGDroneStationInfo>>>(Drones);

    const auto Shoot = [&](const TCHAR *Name, const TCHAR *Tier, FHyperdronesRoute Route, AFGDroneStationInfo *Next) {
        Home->mDisplayName = FText::FromString(FString(TEXT("Hyper Drone Port ")) + Tier);
        Refer(Home, TEXT("mInfo"), Route.Home);
        Refer(Home, TEXT("mStationDrone"), GetMutableDefault<AFGDroneVehicle>());
        Refer(Route.Home, TEXT("mPairedStation"), Next);
        Store->Routes.Reset();
        if (Route.Stops.Num())
            Store->Routes.Add(Route);
        TStrongObjectPtr<UHyperdronesRouteWidget> Window(NewObject<UHyperdronesRouteWidget>());
        Window->Initialize();
        Window->mInteractObject = Home;
        const TSharedRef<SWidget> Slate = Window->TakeWidget();
        FWidgetRenderer Renderer(true, true);
        const float Scale = 1.5f;
        const FVector2D Pixels = FVector2D(1300, 860) * Scale; // trimmed to the window after
        TStrongObjectPtr<UTextureRenderTarget2D> Target(FWidgetRenderer::CreateTargetFor(Pixels, TF_Bilinear, true));
        for (int32 Pass = 0; Pass < 3; ++Pass) // wrapped text settles after the first
        {
            Renderer.DrawWidget(Target.Get(), Slate, Scale, Pixels, 0);
            FlushRenderingCommands();
        }
        TArray<FColor> Data;
        Target->GameThread_GetRenderTargetResource()->ReadPixels(Data);
        for (FColor &Pixel : Data)
            Pixel.A = 255;
        TArray64<uint8> PNG;
        FImageUtils::PNGCompressImageArray(Pixels.X, Pixels.Y, Data, PNG);
        TestTrue(FString::Printf(TEXT("Saved %s"), Name), FFileHelper::SaveArrayToFile(PNG, *(Out / Name + TEXT(".png"))));
        Window->ReleaseSlateResources(true);
    };
    using ECargo = EHyperdronesCargo;
    const auto Route = [&Listed](AFGDroneStationInfo *From, TArray<AFGDroneStationInfo *> All, TArray<FHyperdronesStop> Stops, EHyperdronesOrder Order = EHyperdronesOrder::Turns, int32 Load = 0,
                                 int32 Wait = 0) {
        Listed.Reset();
        for (AFGDroneStationInfo *Each : All)
            Listed.Add(Each);
        FHyperdronesRoute R;
        R.Home = From;
        R.Stops = Stops;
        R.Order = Order;
        R.MinLoad = Load;
        R.LongestWait = Wait;
        return R;
    };

    auto *Iron = Port(TEXT("Iron Hub"), 0), *Steel = Port(TEXT("Steel Works"), 640), *Motors = Port(TEXT("Motor Plant"), 1180), *Frames = Port(TEXT("Frame Factory"), 1455),
         *Coal = Port(TEXT("Coal Ridge"), 1890), *Quartz = Port(TEXT("Quartz Cave"), 2310), *Sulfur = Port(TEXT("Sulfur Lake"), 2745), *Oil = Port(TEXT("Oil Coast"), 3120),
         *North = Port(TEXT("North Outpost"), 4260);
    const TArray<AFGDroneStationInfo *> All = {Iron, Steel, Motors, Frames, Coal, Quartz, Sulfur, Oil, North};

    Shoot(TEXT("window-empty"), TEXT("Mk.1"), Route(Iron, All, {}), nullptr);
    Shoot(TEXT("window-route"), TEXT("Mk.4"),
          Route(Iron, All, {{Steel, 8000, ECargo::DropOff}, {Motors, 0, ECargo::Both}, {Coal, 0, ECargo::PickUp}, {Oil, 3000, ECargo::DropOff}}, EHyperdronesOrder::Turns, 80, 120), Steel);
    Shoot(TEXT("window-stock"), TEXT("Mk.4"),
          Route(Iron, All, {{Steel, 10000, ECargo::DropOff}, {Motors, 4000, ECargo::DropOff}, {Frames, 2000, ECargo::DropOff}}, EHyperdronesOrder::LowestStock, 50), Motors);
    auto Collect = Route(Iron, All, {{Coal, 0, ECargo::PickUp}, {Quartz, 0, ECargo::PickUp}, {Sulfur, 0, ECargo::PickUp}}, EHyperdronesOrder::Turns, 100);
    Collect.Wait = EHyperdronesWait::Load;
    Shoot(TEXT("window-collect"), TEXT("Mk.3"), Collect, nullptr);
    Shoot(TEXT("window-swap"), TEXT("Mk.2"), Route(Iron, All, {{Motors, 0, ECargo::Both}}, EHyperdronesOrder::Turns, 80, 300), Motors);

    Listed.Reset();
    Store->Routes.Reset();
    for (const TCHAR *Name : {TEXT("mInfo"), TEXT("mStationDrone")})
        Refer(Home, Name, nullptr);
    return true;
}
#endif
