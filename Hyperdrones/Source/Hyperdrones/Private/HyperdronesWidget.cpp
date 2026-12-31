// The route window of a Hyper port: its stops in order with their stock targets, the other ports to add, and when to leave.
#include "Buildables/FGBuildableDroneStation.h"
#include "FGDroneStationInfo.h"
#include "FGDroneSubsystem.h"
#include "FGHUD.h"
#include "FGInputLibrary.h"
#include "FGPlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Hyperdrones.h"
#include "HyperdronesStyle.h"
#include "HyperdronesTiers.h"
#include "InputCoreTypes.h"
#include "UI/FGGameUI.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SOverlay.h"

namespace
{
using namespace HyperdronesUi;

bool IsTyping()
{
    const TSharedPtr<SWidget> Focus = FSlateApplication::Get().GetKeyboardFocusedWidget();
    return Focus && Focus->GetType() == FName(TEXT("SEditableText"));
}
FText UseKey(APlayerController *Player)
{
    const FText Key = Player ? UFGInputLibrary::GetInputActionNameAsText(Player, FName(TEXT("PlayerActions_Use"))) : FText();
    return Key.IsEmpty() ? FText::FromString(TEXT("E")) : Key;
}
FText NameOf(const AFGDroneStationInfo *Port)
{
    const FString Name = Port ? Port->GetBuildingTag_Implementation() : FString();
    return Name.IsEmpty() ? NSLOCTEXT("Hyperdrones", "UiUnnamed", "Unnamed port") : FText::FromString(Name);
}
/** A typed whole number: anything but digits is passed over, so "1,200" and "1 200" both read 1200. */
int32 Typed(const FString &Text, int32 Most)
{
    int64 Value = 0;
    for (const TCHAR Char : Text)
        if (Char >= '0' && Char <= '9')
            Value = FMath::Min<int64>(Value * 10 + (Char - '0'), Most);
    return int32(Value);
}
int32 Typed(const TSharedPtr<SEditableTextBox> &Box, int32 Most) { return Box ? Typed(Box->GetText().ToString(), Most) : 0; }
FText NumberOrBlank(int32 Value) { return Value > 0 ? FText::FromString(FString::FromInt(Value)) : FText::GetEmpty(); }

FText NameOf(EHyperdronesCargo Cargo)
{
    return Cargo == EHyperdronesCargo::DropOff  ? NSLOCTEXT("Hyperdrones", "UiDropOff", "Drop off")
           : Cargo == EHyperdronesCargo::PickUp ? NSLOCTEXT("Hyperdrones", "UiPickUp", "Pick up")
                                                : NSLOCTEXT("Hyperdrones", "UiBoth", "Both");
}

TSharedRef<SWidget> Caption(const FText &Value) { return Line(Value, 12, TextMuted, true); }
TSharedRef<SEditableTextBox> NumberField(int32 Value, const FText &Hint, TFunction<void(const FText &)> Changed = nullptr)
{
    return SNew(SEditableTextBox).Style(&InputStyle()).Text(NumberOrBlank(Value)).HintText(Hint).MaximumLength(9).SelectAllTextWhenFocused(true).ClearKeyboardFocusOnCommit(false).OnTextChanged_Lambda([Changed](const FText &Text) {
        if (Changed)
            Changed(Text);
    });
}
TSharedRef<SWidget> Labelled(const FText &Label, const TSharedRef<SWidget> &Body)
{
    return SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 5)[Caption(Label)] + SVerticalBox::Slot().AutoHeight()[Body];
}
} // namespace

UHyperdronesRouteWidget::UHyperdronesRouteWidget(const FObjectInitializer &ObjectInitializer) : Super(ObjectInitializer)
{
    mSupportsCaching = false;
    mSupportsStacking = false;
    SetIsFocusable(true);
    mUseKeyboard = true;
    mUseMouse = true;
    mCaptureInput = true;
    mDisablePlayerActions = true;
    mDisableBuildGunActions = true;
    mDisablePlayerEquipmentManagement = true;
    mFlushMouseKeysOnOpen = true;
    mDesiredHorizontalAlignment = HAlign_Fill;
    mDesiredVerticalAlignment = VAlign_Fill;
    mDesiredAlignmentSize = FSlateChildSize(ESlateSizeRule::Fill);
}

AFGDroneStationInfo *UHyperdronesRouteWidget::Home() const
{
    const auto *Port = Cast<AFGBuildableDroneStation>(mInteractObject);
    return Port ? Port->GetInfo() : nullptr;
}

TSharedRef<SWidget> UHyperdronesRouteWidget::RebuildWidget()
{
    const auto *Port = Cast<AFGBuildableDroneStation>(mInteractObject);
    const AHyperdronesSubsystem *Subsystem = HyperdronesStore(this);
    if (const FHyperdronesRoute *Now = Subsystem ? Subsystem->Find(Home()) : nullptr)
        Edited = *Now;
    Edited.Home = Home();

    const auto Status = [this] {
        const AHyperdronesSubsystem *Store = HyperdronesStore(this);
        const FHyperdronesRoute *Route = Store ? Store->Find(Home()) : nullptr;
        const auto *Station = Cast<AFGBuildableDroneStation>(mInteractObject);
        if (!Route)
            return NSLOCTEXT("Hyperdrones", "UiNoRoute", "No route: works as a vanilla port. Add stops to make one.");
        if (!Station || !Station->GetStationDrone())
            return NSLOCTEXT("Hyperdrones", "UiNoDrone", "This port has no drone. Build one on it.");
        if (Route->Wait == EHyperdronesWait::Stock)
            return NSLOCTEXT("Hyperdrones", "UiWaitStock", "Waiting: every stop has what it needs.");
        if (Route->Wait == EHyperdronesWait::Load)
            return NSLOCTEXT("Hyperdrones", "UiWaitLoad", "Waiting for a big enough load.");
        const AFGDroneStationInfo *Next = Station->GetInfo() ? Station->GetInfo()->GetPairedStation() : nullptr;
        return Next ? FText::Format(NSLOCTEXT("Hyperdrones", "UiGoing", "Serving {0}"), NameOf(Next)) : FText::GetEmpty();
    };
    const auto TitleBar = Surface(
        SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(16, 0)[Line(Port ? Port->mDisplayName : FText::GetEmpty(), 18)] +
            SHorizontalBox::Slot().AutoWidth()[SNew(SBox).ToolTipText(NSLOCTEXT("Hyperdrones", "UiClose", "Close")).WidthOverride(54).HeightOverride(42)[Action(FText::FromString(TEXT("×")), [this] { return Close(); })]],
        FSlateColor(Hex(TEXT("3E3E3E"))), FMargin(0));
    const auto Identity = Surface(SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Line(NameOf(Home()), 16)] +
                                      SHorizontalBox::Slot().FillWidth(1.4f).HAlign(HAlign_Right).VAlign(VAlign_Center)[Line(TAttribute<FText>::CreateLambda(Status), 14, Orange, true)],
                                  FSlateColor(PanelRaised), FMargin(16, 10));

    const auto OrderButton = [this](EHyperdronesOrder Order, const FText &Label) {
        return Action(
            Label,
            [this, Order] {
                Edited.Order = Order;
                return FReply::Handled();
            },
            [this, Order] { return Edited.Order == Order; });
    };
    LoadField = NumberField(Edited.MinLoad, NSLOCTEXT("Hyperdrones", "UiLoadAny", "Any"));
    WaitField = NumberField(Edited.LongestWait, NSLOCTEXT("Hyperdrones", "UiWaitForever", "No limit"));
    // A shortcut: 100% and no time limit. Again: any load.
    const auto FullButton = Action(
        NSLOCTEXT("Hyperdrones", "UiFullLoad", "Full load"),
        [this] {
            LoadField->SetText(NumberOrBlank(WaitsForFull() ? 0 : 100));
            WaitField->SetText(FText::GetEmpty());
            return FReply::Handled();
        },
        [this] { return WaitsForFull(); });
    const auto Stops = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[Caption(NSLOCTEXT("Hyperdrones", "UiStops", "STOPS, AND THE ITEMS TO KEEP AT EACH"))] +
                       SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(330)[SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll) + SScrollBox::Slot()[SAssignNew(StopList, SVerticalBox)]]];
    const auto Ports = SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[Caption(NSLOCTEXT("Hyperdrones", "UiPorts", "OTHER PORTS"))] +
                       SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[SAssignNew(SearchField, SEditableTextBox)
                                                                                 .Style(&InputStyle())
                                                                                 .HintText(NSLOCTEXT("Hyperdrones", "UiSearch", "Search"))
                                                                                 .ClearKeyboardFocusOnCommit(false)
                                                                                 .OnTextChanged_Lambda([this](const FText &) { Fill(); })] +
                       SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(282)[SNew(SScrollBox).ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll) + SScrollBox::Slot()[SAssignNew(PortList, SVerticalBox)]]];
    const auto Rules =
        SNew(SVerticalBox) +
        SVerticalBox::Slot().AutoHeight()
            [SNew(SHorizontalBox) +
             SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 20, 0)
                 [Labelled(NSLOCTEXT("Hyperdrones", "UiOrder", "NEXT STOP"),
                           SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[OrderButton(EHyperdronesOrder::Turns, NSLOCTEXT("Hyperdrones", "UiTurns", "In turn"))] +
                               SHorizontalBox::Slot().AutoWidth()[OrderButton(EHyperdronesOrder::LowestStock, NSLOCTEXT("Hyperdrones", "UiLowest", "Lowest stock"))])] +
             SHorizontalBox::Slot().FillWidth(1.4f).Padding(0, 0, 14, 0)
                 [Labelled(NSLOCTEXT("Hyperdrones", "UiLoad", "WAIT FOR A LOAD OF (%)"),
                           SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[FullButton] + SHorizontalBox::Slot().FillWidth(1)[LoadField.ToSharedRef()])] +
             SHorizontalBox::Slot().FillWidth(1)[Labelled(NSLOCTEXT("Hyperdrones", "UiWait", "BUT NO LONGER THAN (S)"), WaitField.ToSharedRef())]] +
        SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
            [Text(NSLOCTEXT("Hyperdrones", "UiHint", "A stop is skipped once its port holds the items to keep, or has no room for the load if that is blank. A changed route counts from the drone's next landing here."), 12,
                  TextMuted)] +
        SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
            [Text(NSLOCTEXT("Hyperdrones", "UiHintPickUp", "A stop with items to pick up is visited even when it needs nothing. Waiting for a load counts the items there too."), 12, TextMuted)];
    const auto Footer = Surface(
        SNew(SHorizontalBox) +
            SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
                [SNew(SBox).MinDesiredWidth(140)[Action(NSLOCTEXT("Hyperdrones", "UiSave", "Save"), [this] { return Save(); }, [] { return true; })]] +
            SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 14, 0)[Action(NSLOCTEXT("Hyperdrones", "UiPortMenu", "Port menu"), [this] { return PortMenu(); })] +
            SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                [Line(FText::Format(NSLOCTEXT("Hyperdrones", "UiKeys", "{0} or Esc closes without saving"), UseKey(GetOwningPlayer())), 12, TextMuted)] +
            SHorizontalBox::Slot().AutoWidth()[Action(NSLOCTEXT("Hyperdrones", "UiCancel", "Cancel"), [this] { return Close(); })],
        FSlateColor(PanelRaised), FMargin(14, 10));
    const auto Window =
        SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[TitleBar] +
        SVerticalBox::Slot().AutoHeight()
            [Surface(SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[Identity] +
                         SVerticalBox::Slot().AutoHeight().Padding(0, 8)
                             [SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1.6f).Padding(0, 0, 8, 0)[Surface(Stops, FSlateColor(PanelRaised), FMargin(14))] +
                              SHorizontalBox::Slot().FillWidth(1)[Surface(Ports, FSlateColor(PanelRaised), FMargin(14))]] +
                         SVerticalBox::Slot().AutoHeight()[Surface(Rules, FSlateColor(PanelRaised), FMargin(14))] + SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[Footer],
                     FSlateColor(Panel), FMargin(8))];
    // Shrunk to fit a small screen or a large interface scale.
    SAssignNew(ContentRoot, SBox)[SNew(SOverlay) + SOverlay::Slot()[Surface(SNullWidget::NullWidget, FSlateColor(FLinearColor(0, 0, 0, .38f)), FMargin(0))] +
                                  SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)
                                      [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[SNew(SBox).WidthOverride(1240)[Window]]]];
    Fill();
    return ContentRoot.ToSharedRef();
}

void UHyperdronesRouteWidget::Fill()
{
    if (!StopList || !PortList)
        return;
    StopList->ClearChildren();
    PortList->ClearChildren();
    Edited.Stops.RemoveAll([](const FHyperdronesStop &Stop) { return !IsValid(Stop.Port); });
    // Kept by port, not by index: the list may have changed by the time a button is clicked.
    const auto Move = [this](AFGDroneStationInfo *Port, int32 By) {
        const int32 At = Edited.Stops.IndexOfByPredicate([Port](const FHyperdronesStop &Stop) { return Stop.Port == Port; });
        if (Edited.Stops.IsValidIndex(At) && Edited.Stops.IsValidIndex(At + By))
            Edited.Stops.Swap(At, At + By);
        Fill();
        return FReply::Handled();
    };
    int32 Number = 0;
    for (const FHyperdronesStop &Stop : Edited.Stops)
    {
        AFGDroneStationInfo *Port = Stop.Port;
        const auto Keep = NumberField(Stop.Keep, NSLOCTEXT("Hyperdrones", "UiKeepFull", "Until full"), [this, Port](const FText &Value) {
            if (FHyperdronesStop *Of = Edited.Stops.FindByPredicate([Port](const FHyperdronesStop &Each) { return Each.Port == Port; }))
                Of->Keep = Typed(Value.ToString(), FHyperdronesRoute::MaxKeep);
        });
        StopList->AddSlot().AutoHeight().Padding(0, 0, 4, 6)
            [SNew(SHorizontalBox) +
             SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Line(FText::Format(NSLOCTEXT("Hyperdrones", "UiStop", "{0}. {1}"), FText::AsNumber(++Number), NameOf(Port)), 14)] +
             SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)[SNew(SBox).WidthOverride(104)[Action(NameOf(Stop.Cargo), [this, Port] {
                 if (FHyperdronesStop *Of = Edited.Stops.FindByPredicate([Port](const FHyperdronesStop &Each) { return Each.Port == Port; }))
                     Of->Cargo = EHyperdronesCargo((uint8(Of->Cargo) + 1) % 3);
                 Fill();
                 return FReply::Handled();
             })]] +
             // Nothing is kept at a stop that only sends. As wide as "Until full" is in Russian.
             SHorizontalBox::Slot().AutoWidth().Padding(6, 0)[SNew(SBox).WidthOverride(190).Visibility(Stop.Cargo == EHyperdronesCargo::PickUp ? EVisibility::Hidden : EVisibility::Visible)[Keep]] +
             SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[Action(FText::FromString(TEXT("▲")), [Move, Port] { return Move(Port, -1); }, nullptr, NSLOCTEXT("Hyperdrones", "UiUp", "Up"))] +
             SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)[Action(FText::FromString(TEXT("▼")), [Move, Port] { return Move(Port, 1); }, nullptr, NSLOCTEXT("Hyperdrones", "UiDown", "Down"))] +
             SHorizontalBox::Slot().AutoWidth()[Action(FText::FromString(TEXT("×")), [this, Port] {
                 Edited.Stops.RemoveAll([Port](const FHyperdronesStop &Each) { return Each.Port == Port; });
                 Fill();
                 return FReply::Handled();
             }, nullptr, NSLOCTEXT("Hyperdrones", "UiRemove", "Remove"))]];
    }
    if (Edited.Stops.IsEmpty())
        StopList->AddSlot().AutoHeight()[Text(NSLOCTEXT("Hyperdrones", "UiNoStops", "None yet. Add ports from the list on the right."), 13, TextMuted)];

    const AFGDroneSubsystem *Drones = AFGDroneSubsystem::Get(GetWorld());
#if WITH_DEV_AUTOMATION_TESTS
    if (FHyperdronesWikiWorld::Drones)
        Drones = FHyperdronesWikiWorld::Drones;
#endif
    const AFGDroneStationInfo *From = Home();
    if (!Drones || !From)
        return;
    const FString Search = SearchField ? SearchField->GetText().ToString().TrimStartAndEnd() : FString();
    TArray<AFGDroneStationInfo *> Others;
    for (AFGDroneStationInfo *Port : Drones->GetAllStations())
        if (IsValid(Port) && Port != From && !Edited.Stops.ContainsByPredicate([Port](const FHyperdronesStop &Stop) { return Stop.Port == Port; }) &&
            (Search.IsEmpty() || NameOf(Port).ToString().Contains(Search)))
            Others.Add(Port);
    const auto Distance = [From](const AFGDroneStationInfo &Port) { return FVector::Dist(From->GetStationLocation(), Port.GetStationLocation()); };
    Others.Sort([&](const AFGDroneStationInfo &A, const AFGDroneStationInfo &B) { return Distance(A) < Distance(B); });
    for (AFGDroneStationInfo *Port : Others)
        PortList->AddSlot().AutoHeight().Padding(0, 0, 4, 6)
            [SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Line(NameOf(Port), 14)] +
             SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)
                 [Line(FText::Format(NSLOCTEXT("Hyperdrones", "UiDistance", "{0} m"), FText::AsNumber(FMath::RoundToInt(Distance(*Port) / 100.))), 12, TextMuted)] +
             SHorizontalBox::Slot().AutoWidth()[Action(NSLOCTEXT("Hyperdrones", "UiAdd", "Add"), [this, Weak = TWeakObjectPtr<AFGDroneStationInfo>(Port)] {
                 if (Weak.IsValid() && Edited.Stops.Num() < FHyperdronesRoute::MaxStops)
                     Edited.Stops.Add({Weak.Get(), 0});
                 Fill();
                 return FReply::Handled();
             })]];
    if (Others.IsEmpty())
        PortList->AddSlot().AutoHeight()[Text(NSLOCTEXT("Hyperdrones", "UiNoPorts", "No other ports to add."), 13, TextMuted)];
}

void UHyperdronesRouteWidget::NativeConstruct()
{
    Super::NativeConstruct();
    SetAllNavigationRules(EUINavigationRule::Wrap, NAME_None); // Tab stays in the window
    // Focus on the window, not a field, so the Use key closes it straight away.
    SetKeyboardFocus();
}

bool UHyperdronesRouteWidget::WaitsForFull() const { return Typed(LoadField, 100) == 100 && Typed(WaitField, FHyperdronesRoute::MaxWait) == 0; }

FReply UHyperdronesRouteWidget::Save()
{
    Edited.MinLoad = Typed(LoadField, 100);
    Edited.LongestWait = Typed(WaitField, FHyperdronesRoute::MaxWait);
    auto *Player = Cast<AFGPlayerController>(GetOwningPlayer());
    if (auto *Remote = Player ? Player->GetRemoteCallObjectOfClass<UHyperdronesRemoteCallObject>() : nullptr)
        Remote->Server_SetRoute(Edited);
    return Close();
}

FReply UHyperdronesRouteWidget::PortMenu()
{
    UObject *Port = mInteractObject;
    const auto *Player = GetOwningPlayer();
    auto *HUD = Player ? Cast<AFGHUD>(Player->GetHUD()) : nullptr;
    UClass *Game = LoadClass<UFGInteractWidget>(nullptr, TEXT("/Game/FactoryGame/Buildable/Factory/DroneStation/UI/BPW_Drone_Port.BPW_Drone_Port_C"));
    Close();
    if (HUD && Port && Game)
        HUD->OpenInteractUI(Game, Port);
    return FReply::Handled();
}

// As the other Hyper mods close their windows: PopWidget is the teardown the game itself uses.
FReply UHyperdronesRouteWidget::Close()
{
    if (bClosing)
        return FReply::Handled();
    bClosing = true;
    if (auto *Player = GetOwningPlayer())
        if (auto *HUD = Cast<AFGHUD>(Player->GetHUD()))
            if (auto *GameUI = HUD->GetGameUI())
                GameUI->PopWidget(this);
    SetVisibility(ESlateVisibility::Collapsed);
    if (ContentRoot)
        ContentRoot->SetContent(SNullWidget::NullWidget);
    RemoveFromParent();
    return FReply::Handled();
}

FReply UHyperdronesRouteWidget::NativeOnPreviewKeyDown(const FGeometry &Geometry, const FKeyEvent &Key)
{
    const FKey Pressed = Key.GetKey();
    if (Pressed == EKeys::Escape)
        return Close();
    // Not while typing, where it's a letter, and not on repeat, so holding the press that opened the window doesn't shut it.
    if (!Key.IsRepeat() && !IsTyping() && UFGInputLibrary::GetAbbreviatedKeyName(Pressed).EqualTo(UseKey(GetOwningPlayer())))
        return Close();
    if (Pressed == EKeys::Tab) // the game leaves it out of its menus too
        return FReply::Handled().SetNavigation(Key.IsShiftDown() ? EUINavigation::Previous : EUINavigation::Next, ENavigationGenesis::Keyboard);
    return Super::NativeOnPreviewKeyDown(Geometry, Key);
}

FReply UHyperdronesRouteWidget::NativeOnKeyDown(const FGeometry &Geometry, const FKeyEvent &Key)
{
    if (Key.GetKey() == EKeys::Escape)
        return Close();
    // What a field left over must not reach the game behind it.
    return IsTyping() ? FReply::Handled() : Super::NativeOnKeyDown(Geometry, Key);
}

void UHyperdronesRouteWidget::ReleaseSlateResources(bool ReleaseChildren)
{
    Super::ReleaseSlateResources(ReleaseChildren);
    ContentRoot.Reset();
    StopList.Reset();
    PortList.Reset();
    SearchField.Reset();
    LoadField.Reset();
    WaitField.Reset();
}
