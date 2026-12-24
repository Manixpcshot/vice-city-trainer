#define NOMINMAX
#include "kerosene.h"
#include "f8_menu.h"
#include "f8_pad.h"
#include "lucia_looks.h"
#include "trainer_locale.h"
#include "story_saves.h"

#include <shellapi.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iterator>
#include <map>
#include <string_view>
#include <tuple>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "xinput9_1_0.lib")

HMODULE g_module = nullptr;
extern bool g_unloaded;
bool g_unloaded = false;

namespace {

DWORD menuKey() {
    switch (ui::layer()) {
    case ui::Layer::Larp: return VK_F4;
    case ui::Layer::Victory: return VK_F7;
    default: return VK_F8;
    }
}

const char* menuKeyLabel() {
    switch (menuKey()) {
    case VK_F4: return "F4";
    case VK_F7: return "F7";
    default: return "F8";
    }
}
enum class Option {
    None, Health, Ammo, Focus, Stamina, Jason, Lucia, VehicleGod,
    SpawnCar, SpawnSport, SpawnService, SpawnBoat, Garage, SpawnFavorite, SpawnLastGarageVehicle, ToggleFavorite,
    Repair, Fuel, RemoveTracker, RegisterCar, SpawnSavedCar, RemoveSavedCar, Cash, Bag, BuckMe,
    AppearanceTools, WearMandy, NakedMandy, WearLuciaLook, SwimsuitDancer, RepairJason, Relationship, Weight, Muscle, Strength, Cardio, FocusLevel, WantedLevel, WantedLock, FixGame, AddWeapon, StorySaves, StoryBrowse, StoryQueue, StorySources, StoryResult, NakedLucia, Aircraft, SpawnHelicopter, SpawnPlane, SpawnMilitaryAircraft, SpawnMotorcycle, AddCash
};

struct Row { Option id; const char* title; const char* detail; };
constexpr Row playerRows[] = {
    {Option::Health, "Unlimited Health", "Stay at full health"},
    {Option::Ammo, "Unlimited Ammo", "Fire without reloading"},
    {Option::Focus, "Unlimited Focus", "Keep unlocked Focus charged"},
    {Option::Stamina, "Unlimited Stamina", "Refill stamina while you move"}
};
constexpr Row profileRows[] = {
    {Option::Jason, "Jason's Profile", "Left / right to choose, Enter to apply"},
    {Option::Lucia, "Lucia's Profile", "Left / right to choose, Enter to apply"},
    {Option::Relationship, "Relationship", "Set Jason and Lucia's relationship"},
    {Option::WantedLevel, "Wanted Level", "Left / right to set 0 to 5 stars"},
    {Option::WantedLock, "Lock Wanted", "At zero, clear Heat and make police ignore you"}
};
constexpr Row carRows[] = {
    {Option::SpawnCar, "Street Cars", "Choose a model with left / right"},
    {Option::SpawnSport, "Sport Builds", "Ready-made builds · F to favorite"},
    {Option::SpawnService, "Service Vehicles", "Pick a police or service vehicle"},
    {Option::SpawnBoat, "Boats & Jet Skis", "Open water near shore · F to favorite"},
    {Option::Aircraft, "Aircraft & Bikes", "Open the aircraft and motorcycle spawner"},
    {Option::Garage, "Trainer Garage", "Sport builds, boats and favorites"},
    {Option::VehicleGod, "Indestructible Car", "Protect your current vehicle and tyres"},
    {Option::Repair, "Repair Vehicle", "Fix your current vehicle"},
    {Option::Fuel, "Refuel Vehicle", "Fill the current vehicle's tank"},
};
constexpr Row garageRows[] = {
    {Option::SpawnSport, "Sport Builds", "Ready-made builds · F to favorite"},
    {Option::SpawnBoat, "Boats & Jet Skis", "Open water near shore · F to favorite"},
    {Option::SpawnFavorite, "Favorites", "Enter to spawn · F to remove"},
    {Option::SpawnLastGarageVehicle, "Spawn Again", "Repeat the last sport build or boat this session"},
    {Option::RemoveTracker, "Remove Vehicle Tracker", "Remove the tracker from the car you're in"},
    {Option::RegisterCar, "Register in Trainer Garage", "Save the current car, even with a tracker"},
    {Option::SpawnSavedCar, "Spawn Registered Car", "Left / right to pick a trainer garage slot"},
    {Option::RemoveSavedCar, "Clear Trainer Garage Slot", "Left / right to choose the slot to clear"},
};
constexpr Row moneyRows[] = {
    {Option::Cash, "Unlimited Cash", "Refill pocket cash automatically"},
    {Option::Bag, "Fill Cash Bag", "Top up pocket cash to $20,000"},
    {Option::BuckMe, "Fill BuckMe", "Add to Checking up to the selected BuckMe cap"},
    {Option::AddCash, "Add Cash", "Choose an amount and press Enter"}
};
constexpr Row appearanceToggle{Option::AppearanceTools, "Character Appearance Tools", "Enable manual outfit changes for this session"};
constexpr Row outfitOffRows[] = {
    appearanceToggle,
    {Option::FixGame, "Restore Game", "Restore Jason and Lucia, keep money"}
};
constexpr Row outfitRows[] = {
    appearanceToggle,
    {Option::WearMandy, "Mandy", "Keep Lucia as the story character"},
    {Option::WearLuciaLook, "Lucia's Looks", "Pick a club look with left / right"},
    {Option::SwimsuitDancer, "Club Dancer · Swimsuit", "Wear only the black swimsuit"},
    {Option::NakedMandy, "Naked Mandy", "Remove clothing and keep Mandy's look"},
    {Option::NakedLucia, "Naked Lucia", "Remove clothing from the original Lucia"},
    {Option::FixGame, "Restore Game", "Restore Jason and Lucia, keep money"}
};

constexpr Row fitnessRows[] = {
    {Option::Weight, "Body Weight", "Body size attribute, 0 to 100 percent"},
    {Option::Muscle, "Muscle Mass", "Muscle attribute, 0 to 100 percent"},
    {Option::Strength, "Strength Level", "Strength and melee stamina, level 1 to 4"},
    {Option::Cardio, "Cardio Level", "Stamina and recovery, level 1 to 4"},
    {Option::FocusLevel, "Focus Level", "Focus capacity and recovery, level 1 to 4"}
};

constexpr Row fixRows[] = {
    {Option::FixGame, "Restore Game", "Restore Jason and Lucia, keep money"},
    {Option::RepairJason, "Repair Jason's Live Appearance", "Restore Jason's body and outfit during gameplay"},
    {Option::StorySaves, "Story Saves", "Browse and add manual story saves"}
};

constexpr Row storyRows[] = {
    {Option::StoryBrowse, "Choose save ZIP", "Select a downloaded story save archive"},
    {Option::StoryQueue, "Add save to game", "Left / right to choose, Enter to queue"},
    {Option::StorySources, "Chapter download links", "Left / right for chapter, Enter to open"},
    {Option::StoryResult, "Last save import", "Check the result after reopening VODKA"}
};
constexpr const wchar_t* chapterUrls[] = {
    L"https://libertycity.net/files/gta-6/249437-savegame-prologue-completed-1-0-2-1.html",
    L"https://libertycity.net/files/gta-6/249424-savegames-chapter-2-3039-1-0-2-1-xbox.html",
    L"https://libertycity.net/files/gta-6/248575-after-the-full-house-mission-chapter-3.html",
    L"https://github.com/LilBigJP/ztrx-ps5-save-import/tree/main/examples/company-cars-70pct",
    L"https://libertycity.net/files/gta-6/249343-100-completion-save-after-the-end-of.html"
};

constexpr Row aircraftRows[] = {
    {Option::SpawnMotorcycle, "Motorcycles", "Choose a motorcycle and press Enter"},
    {Option::SpawnHelicopter, "Helicopters", "Choose a helicopter and press Enter"},
    {Option::SpawnPlane, "Airplanes", "Choose an airplane and press Enter"},
    {Option::SpawnMilitaryAircraft, "Military Aircraft", "One fighter jet and two attack helicopters"}
};

struct AircraftChoice {
    const char* label;
    const char* model;
    float halfWidth;
    float halfLength;
    float baseHeight;
};

constexpr AircraftChoice helicopters[] = {
    {"Maverick", "maverick", 7.5f, 9.5f, 2.f},
    {"Police Maverick", "polmav", 7.5f, 9.5f, 2.f},
    {"Swift", "swift", 8.f, 10.f, 2.f},
    {"Volatus", "volatus", 8.f, 10.f, 2.f}
};

constexpr AircraftChoice airplanes[] = {
    {"Duster", "duster", 6.5f, 6.f, 1.8f},
    {"Mammatus", "mammatus", 7.f, 6.f, 1.8f},
    {"Mallard", "mallard", 7.f, 6.f, 1.8f},
    {"Streamer 216-C", "216cstreamer", 11.f, 9.f, 2.4f},
    {"Shamal", "shamal", 10.f, 11.f, 2.5f}
};

constexpr AircraftChoice militaryAircraft[] = {
    {"P-996 Lazer", "lazer", 6.f, 10.f, 2.5f},
    {"Buzzard", "buzzard", 7.f, 8.f, 2.f},
    {"Valkyrie", "valkyrie", 9.f, 11.f, 2.5f}
};

struct AircraftGroup {
    Option row;
    const AircraftChoice* models;
    int count;
};
constexpr AircraftGroup aircraftGroups[] = {
    {Option::SpawnHelicopter, helicopters, std::size(helicopters)},
    {Option::SpawnPlane, airplanes, std::size(airplanes)},
    {Option::SpawnMilitaryAircraft, militaryAircraft, std::size(militaryAircraft)}
};

int aircraftGroup(Option option) {
    for (int i = 0; i < static_cast<int>(std::size(aircraftGroups)); ++i)
        if (aircraftGroups[i].row == option) return i;
    return -1;
}

struct CarChoice { const char* label; const char* model; uint32_t preset = 0; };
constexpr CarChoice motorcycles[] = {
    {"Carbon RS", "carbonrs"}, {"Double-T", "double"}, {"SFB 1000", "sfb1000"}, {"Lectro", "lectro"},
    {"Sanchez", "sanchez"}, {"Manchez", "manchez"}, {"Enduro", "enduro"}, {"Zombie Bobber", "zombieb"}
};
constexpr CarChoice cars[] = {
    {"Tempesta", "tempesta"}, {"Thrax", "thrax"}, {"Emerus", "emerus"},
    {"Furia", "furia"}, {"Zorrusso", "zorrusso"}, {"Banshee", "banshee"},
    {"Comet Retro", "cometretro"}, {"Vitello", "vitello"}, {"Growler", "growler"}, {"Itali RSX", "italirsx"},
    {"Cheetah Classic", "cheetah2"}, {"Infernus Classic", "infernus2"}, {"Dominator", "dominator9"},
    {"Buffalo STX", "buffalo6"}, {"Sultan", "sultan"}, {"Carbonizzare", "carbonizzare"},
    {"Jugular", "jugular"}, {"Vectre", "vectre"}, {"Gauntlet", "gauntlet4"},
    {"Elegy", "elegy"}, {"Neon", "neon"}, {"Comet S2", "comet7"}
};
constexpr CarChoice sportBuilds[] = {
    {"Tempesta Wrapped", "tempesta", 0x015C91B5u}, {"Tempesta Black", "tempesta", 0x691E2C3Bu},
    {"Tempesta Custom", "tempesta", 0x62E1CF09u}, {"Coquette Wrapped", "coquette4", 0x5D4BA9DEu},
    {"Coquette Custom", "coquette4", 0x2ADF61F5u}
};
constexpr CarChoice serviceVehicles[] = {
    {"Police Coquette", "coquette4", 0x5E3E0034u}, {"Police Tempesta", "tempesta", 0xAA5C6802u},
    {"Police Buffalo", "buffalo6", 0x845C4327u}, {"Military Patriot", "patriot3", 0x17F1455Eu}
};
constexpr CarChoice boats[] = {
    {"Dinghy", "dinghy"}, {"Seashark", "seashark"}, {"Speeder 700 GT", "speeder700gt"},
    {"Squalo", "squalo"}, {"Blade 500", "blade500"}, {"Lurepredator", "lurepredator"}
};

constexpr int sportCount = std::size(sportBuilds);
constexpr int garageCatalogSize = sportCount + std::size(boats);

const CarChoice& garageChoice(int index) {
    return index < sportCount ? sportBuilds[index] : boats[index - sportCount];
}

struct VehicleGroup { Option row; const CarChoice* choices; int count; };
constexpr VehicleGroup vehicleGroups[] = {
    {Option::SpawnCar, cars, std::size(cars)}, {Option::SpawnSport, sportBuilds, std::size(sportBuilds)},
    {Option::SpawnService, serviceVehicles, std::size(serviceVehicles)}, {Option::SpawnBoat, boats, std::size(boats)},
    {Option::SpawnMotorcycle, motorcycles, std::size(motorcycles)}
};
int vehicleGroup(Option row) {
    for (int i = 0; i < static_cast<int>(std::size(vehicleGroups)); ++i)
        if (vehicleGroups[i].row == row) return i;
    return -1;
}

struct Page { const char* label; const Row* rows; int count; };
constexpr Page pages[] = {
    {"PLAYER", playerRows, std::size(playerRows)},
    {"PROFILE", profileRows, std::size(profileRows)},
    {"CARS", carRows, std::size(carRows)},
    {"MONEY", moneyRows, std::size(moneyRows)},
    {"OUTFIT", outfitRows, std::size(outfitRows)},
    {"FITNESS", fitnessRows, std::size(fitnessRows)},
    {"ARMORY", nullptr, 0},
    {"FIX GAME", fixRows, std::size(fixRows)}
};
constexpr int pageCount = std::size(pages);
constexpr int profilePage = 1, carsPage = 2, moneyPage = 3;
constexpr int outfitPage = 4;
constexpr Page storyPage{"Story Saves", storyRows, std::size(storyRows)};
constexpr Page aircraftPage{"Aircraft & Bikes", aircraftRows, std::size(aircraftRows)};
constexpr Page garagePage{"Trainer Garage", garageRows, std::size(garageRows)};
constexpr Page outfitOffPage{"OUTFIT", outfitOffRows, std::size(outfitOffRows)};
constexpr int armoryPage = 6;
constexpr int armoryListRows = 6;
constexpr const char* profileNames[] = {"Professional", "Hardened", "Violent", "Psycho", "Irredeemable"};
constexpr uint32_t characterKeys[] = {0x257E5BACu, 0x2FE5AF54u}; // Jason, Lucia
constexpr float profileScores[] = {0.f, -26.f, -56.f, -85.f};
constexpr uint64_t getCrimeScore = 0xDBC5FD94E329B1B7ull;
constexpr uint64_t setCrimeScore = 0x4FA3A918D3A62600ull;
constexpr uint64_t getCrimeProfile = 0x6FD083FFCF8D1155ull;
constexpr uint64_t getCrimeCondition = 0x8E7E5529D775CC9Full;
constexpr uint64_t setCrimeCondition = 0xB99BA0E3611EFFBBull;

constexpr uint64_t staminaNative = 0x76405DE098A97F2Full;
constexpr uint64_t focusEnabled = 0xA062B76B21937A68ull;
constexpr uint64_t focusCharge = 0x8C63A2329E25363Cull;
constexpr uint64_t carNative = 0xE5D157829F6B52FEull;
constexpr uint64_t tyresGet = 0x04A118052839F2CCull;
constexpr uint64_t tyresSet = 0xCAEF901A142F5B16ull;
constexpr uint64_t petrolNative = 0x27AF2B2CB362AC7Bull;
constexpr uint64_t petrolRead = 0x9D3825FF88C2ACF0ull;
constexpr uint64_t invincibleNative = 0x3BD903475A3C78C9ull;
constexpr Hash luciaRecord = 0xD058819Fu;
constexpr int64_t cashAmounts[] = {1000, 5000, 10000};
constexpr const char* cashLabels[] = {"$1,000", "$5,000", "$10,000"};
constexpr int64_t checkingLimits[] = {15000, 100000, 500000, 2000000};
constexpr const char* checkingLabels[] = {"$15,000", "$100,000", "$500,000", "$2,000,000"};

struct MenuState {
    bool open = false;
    bool animate = true;
    ULONGLONG openedAt = 0;
    ULONGLONG pageChangedAt = 0;
    bool persian = false;
    bool supported = false;
    int page = 0;
    int selected = 0;
    bool healthOn = false;
    bool ammoOn = false;
    bool focusOn = false;
    bool focusLocked = false;
    bool staminaOn = false;
    bool cashOn = false;
    ULONGLONG nextCash = 0;
    int cashAmount = 0;
    bool vehicleOn = false;
    int profile[2] = {};
    bool profileLoaded = false;
    Option pending = Option::None;
    int pendingValue = 0;
    uint32_t pendingWeapon = 0;
    const std::vector<weapons::CatalogWeapon>* catalog = nullptr;
    std::vector<const weapons::CatalogWeapon*> armoryItems;
    std::vector<int> armoryCategories{-1};
    int armoryFilter = 0;
    int armorySelected = 0;
    const Page* subpage = nullptr;
    int subpageReturnRow = 0;
    int selectedAircraft[std::size(aircraftGroups)]{};
    int storySave = 0;
    int storyChapter = 0;
    int checkingTier = 0;
    int selectedVehicles[std::size(vehicleGroups)]{};
    int garageSlot = 0;
    std::vector<int> favoriteVehicles;
    int selectedFavorite = 0;
    int lastGarageVehicle = -1;
    int relationship = 50;
    int wanted = 0;
    int lockedWanted = 0;
    bool wantedLock = false;
    bool heatPending = false;
    Ped policeIgnored;
    Ped manualHeatPed;
    int fitnessValues[5] = {50, 50, 1, 1, 1};
    uint32_t fitnessCharacter = 0;
    bool fitnessLoaded = false;
    bool busy = false;
    bool appearanceTools = false;
    int luciaLook = 0;
    bool usingController = false;
    f8Pad::Controls controller;
    Option repairPending = Option::None;
    std::string status;
    ULONGLONG statusUntil = 0;
};

MenuState menu;
Ped protectedPed;
Ped ammoPed;
BOOL previousDamageable = TRUE;
Vehicle protectedVehicle;
Vehicle lastSpawned;
uint32_t lastSpawnedPreset = 0;
BOOL vehicleDamageable = TRUE;
BOOL vehicleTyresBurst = TRUE;

// Session snapshots are taken before the first change. No values are guessed for older saves.
struct CrimeSnapshot { bool saved = false; float score = 0; int condition = 0; };
CrimeSnapshot originalProfiles[2];
float originalRelationship = -1.f;
int originalWanted[2] = {-1, -1};
struct FitnessSnapshot { bool saved = false; int ranks[4] = {-1, -1, -1, -1}; int phoneLevel = -1; };
FitnessSnapshot originalFitness[2][5];

const char* tr(const char* value) { return trainerLocale::translated(value, menu.persian); }

void report(const std::string& value) {
    menu.status = tr(value.c_str());
    menu.statusUntil = GetTickCount64() + 4500;
    util::log("Vodka Trainer: %s", value.c_str());
    showNotification(menu.status.c_str());
}

std::wstring favoritesPath() { return util::dataDir() + L"trainer_favorites.ini"; }

std::string favoriteKey(int index) {
    const auto& car = garageChoice(index);
    return util::fmt("%s_%08X", car.model, car.preset);
}

void loadFavorites() {
    util::Ini ini;
    ini.load(favoritesPath());
    menu.favoriteVehicles.clear();
    menu.selectedFavorite = 0;
    for (int i = 0; i < garageCatalogSize; ++i)
        if (ini.get(favoriteKey(i)) == "1") menu.favoriteVehicles.push_back(i);
}

int selectedGarageVehicle(Option option) {
    switch (option) {
    case Option::SpawnSport: return menu.selectedVehicles[vehicleGroup(option)];
    case Option::SpawnBoat: return sportCount + menu.selectedVehicles[vehicleGroup(option)];
    case Option::SpawnFavorite:
        return menu.favoriteVehicles.empty() ? -1 : menu.favoriteVehicles[menu.selectedFavorite];
    case Option::SpawnLastGarageVehicle: return menu.lastGarageVehicle;
    default: return -1;
    }
}

void toggleFavorite(int index) {
    auto updated = menu.favoriteVehicles;
    const auto item = std::lower_bound(updated.begin(), updated.end(), index);
    const bool added = item == updated.end() || *item != index;
    if (added) updated.insert(item, index);
    else updated.erase(item);

    util::Ini ini;
    for (int favorite : updated) ini.set(favoriteKey(favorite), "1");
    if (!ini.save(favoritesPath(), "# Vice City Trainer favorites\n")) {
        report("Could not save favorites");
        return;
    }
    const int previouslySelected = selectedGarageVehicle(Option::SpawnFavorite);
    const auto nextSelection = std::lower_bound(updated.begin(), updated.end(), previouslySelected);
    menu.selectedFavorite = std::max(0, std::min(int(nextSelection - updated.begin()), int(updated.size()) - 1));
    menu.favoriteVehicles = std::move(updated);
    report(added ? "Added to favorites" : "Removed from favorites");
}

int fitnessIndex(Option option) {
    return option >= Option::Weight && option <= Option::FocusLevel
        ? static_cast<int>(option) - static_cast<int>(Option::Weight) : -1;
}

const Page& visiblePage() {
    if (menu.subpage) return *menu.subpage;
    if (menu.page == outfitPage && !menu.appearanceTools) return outfitOffPage;
    return pages[menu.page];
}

const Page* subpageFor(Option option) {
    switch (option) {
    case Option::Aircraft: return &aircraftPage;
    case Option::Garage: return &garagePage;
    case Option::StorySaves: return &storyPage;
    default: return nullptr;
    }
}

void back() {
    if (menu.subpage) {
        menu.subpage = nullptr;
        menu.selected = menu.subpageReturnRow;
    } else menu.open = false;
}

void changePage(int step = 1) {
    menu.subpage = nullptr;
    menu.page = (menu.page + step + pageCount) % pageCount;
    menu.pageChangedAt = GetTickCount64();
    menu.selected = 0;
    menu.profileLoaded = false;
    menu.fitnessLoaded = false;
}

void filterArmory() {
    menu.armoryItems.clear();
    menu.armorySelected = 0;
    if (!menu.catalog) return;
    const int filter = menu.armoryCategories[menu.armoryFilter];
    for (const auto& weapon : *menu.catalog)
        if (filter < 0 || weapon.category == filter) menu.armoryItems.push_back(&weapon);
}

void browseArmory(DWORD key) {
    const int count = static_cast<int>(menu.armoryItems.size());
    if (key == VK_ESCAPE || key == VK_BACK) { back(); return; }
    if (key == VK_TAB) { changePage(); return; }
    if (key == VK_LEFT || key == VK_RIGHT) {
        const int countFilters = static_cast<int>(menu.armoryCategories.size());
        const int step = (key == VK_RIGHT) != menu.persian ? 1 : -1;
        menu.armoryFilter = (menu.armoryFilter + step + countFilters) % countFilters;
        filterArmory();
        return;
    }
    if (!count) return;
    if (key == VK_UP || key == VK_DOWN)
        menu.armorySelected = (menu.armorySelected + (key == VK_UP ? count - 1 : 1)) % count;
    if (key == VK_PRIOR || key == VK_NEXT)
        menu.armorySelected = std::clamp(menu.armorySelected + (key == VK_PRIOR ? -armoryListRows : armoryListRows), 0, count - 1);
    if (key == VK_RETURN && menu.supported && !menu.busy && menu.pending == Option::None) {
        menu.pendingWeapon = menu.armoryItems[menu.armorySelected]->hash;
        menu.pending = Option::AddWeapon;
    }
}

bool canFavorite(Option option) {
    return option == Option::SpawnSport || option == Option::SpawnBoat || option == Option::SpawnFavorite;
}

void handleMenuKey(DWORD key) {
    if (key == menuKey()) {
        menu.open = !menu.open;
        if (menu.open) menu.openedAt = menu.pageChangedAt = GetTickCount64();
        util::log("Vice City Trainer: %s %s menu", menuKeyLabel(), menu.open ? "opened" : "closed");
        return;
    }
    if (!menu.open) return;
    if (key == 'L') {
        menu.persian = !menu.persian;
        util::Ini prefs;
        prefs.seti("persian", menu.persian ? 1 : 0);
        prefs.save(util::dataDir() + L"language.ini", "# Trainer language");
        return;
    }

    if (menu.page == armoryPage) { browseArmory(key); return; }
    const Page& page = visiblePage();
    const Option option = page.rows[menu.selected].id;
    const bool profile = option == Option::Jason || option == Option::Lucia;
    const int who = option == Option::Lucia ? 1 : 0;
    const int step = key == VK_LEFT ? -1 : 1;
    const int stat = fitnessIndex(option);
    const int air = aircraftGroup(option);
    const int vehicle = vehicleGroup(option);
    switch (key) {
    case VK_ESCAPE:
    case VK_BACK: back(); break;
    case VK_TAB: changePage(); break;
    case VK_UP: menu.selected = (menu.selected + page.count - 1) % page.count; break;
    case VK_DOWN: menu.selected = (menu.selected + 1) % page.count; break;
    case VK_LEFT:
    case VK_RIGHT:
        if (vehicle >= 0) {
            const int count = vehicleGroups[vehicle].count;
            menu.selectedVehicles[vehicle] = (menu.selectedVehicles[vehicle] + step + count) % count;
        } else if (option == Option::SpawnFavorite && menu.favoriteVehicles.size() > 1) {
            const int count = static_cast<int>(menu.favoriteVehicles.size());
            menu.selectedFavorite = (menu.selectedFavorite + step + count) % count;
        } else if (option == Option::WearLuciaLook) {
            constexpr int count = std::size(luciaLooks::choices);
            menu.luciaLook = (menu.luciaLook + step + count) % count;
        } else if (option == Option::AddCash) {
            const int count = std::size(cashAmounts);
            menu.cashAmount = (menu.cashAmount + step + count) % count;
        } else if (air >= 0) {
            const int count = aircraftGroups[air].count;
            menu.selectedAircraft[air] = (menu.selectedAircraft[air] + step + count) % count;
        } else if (option == Option::StoryQueue && !storySaves::entries().empty()) {
            const int count = static_cast<int>(storySaves::entries().size());
            menu.storySave = (menu.storySave + step + count) % count;
        } else if (option == Option::StorySources) {
            menu.storyChapter = (menu.storyChapter + step + 5) % 5;
        } else if (profile && menu.profileLoaded) {
            menu.profile[who] = (menu.profile[who] + step + 5) % 5;
        } else if (option == Option::BuckMe) {
            menu.checkingTier = (menu.checkingTier + step + 4) % 4;
        } else if (option == Option::SpawnSavedCar || option == Option::RemoveSavedCar) {
            menu.garageSlot = (menu.garageSlot + step + trainerGarage::capacity) % trainerGarage::capacity;
        } else if (option == Option::WantedLevel || option == Option::WantedLock) {
            menu.wanted = std::clamp(menu.wanted + step, 0, 5);
        } else if (option == Option::Relationship) {
            menu.relationship = std::clamp(menu.relationship + step * 5, 0, 100);
        } else if (stat >= 0 && menu.fitnessLoaded) {
            const int increment = stat < 2 ? 5 : 1;
            const int minimum = stat < 2 ? 0 : 1;
            const int maximum = stat < 2 ? 100 : 4;
            menu.fitnessValues[stat] = std::clamp(menu.fitnessValues[stat] + step * increment, minimum, maximum);
        }
        break;
    case 'F':
        if (!menu.supported || menu.busy || menu.pending != Option::None || !canFavorite(option)) break;
        if (const int index = selectedGarageVehicle(option); index >= 0) {
            menu.pending = Option::ToggleFavorite;
            menu.pendingValue = index;
        }
        break;
    case VK_RETURN: {
        if (menu.supported && (!profile || menu.profileLoaded) && !menu.busy && menu.pending == Option::None) {
            if (const auto* subpage = subpageFor(option)) {
                menu.subpageReturnRow = menu.selected;
                menu.subpage = subpage;
                menu.selected = 0;
                break;
            }
            menu.pending = option;
            if (option == Option::SpawnSport || option == Option::SpawnBoat ||
                option == Option::SpawnFavorite || option == Option::SpawnLastGarageVehicle)
                menu.pendingValue = selectedGarageVehicle(option);
            else if (vehicle >= 0) menu.pendingValue = menu.selectedVehicles[vehicle];
            else if (option == Option::AddCash) menu.pendingValue = menu.cashAmount;
            else if (option == Option::WearLuciaLook) menu.pendingValue = menu.luciaLook;
            else if (air >= 0) menu.pendingValue = menu.selectedAircraft[air];
            else if (profile) menu.pendingValue = menu.profile[who];
            else if (option == Option::BuckMe) menu.pendingValue = menu.checkingTier;
            else if (option == Option::SpawnSavedCar || option == Option::RemoveSavedCar) menu.pendingValue = menu.garageSlot;
            else if (option == Option::Relationship) menu.pendingValue = menu.relationship;
            else if (option == Option::WantedLevel || option == Option::WantedLock) menu.pendingValue = menu.wanted;
            else if (stat >= 0) menu.pendingValue = menu.fitnessValues[stat];
        }
        break;
    }
    }
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL repeated, BOOL released) {
    if (repeated || released) return;
    if (key == menuKey()) {
        menu.usingController = false;
        menu.controller.cancelNavigation();
        handleMenuKey(key);
        return;
    }
    switch (key) {
    case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
    case VK_TAB: case VK_ESCAPE: case VK_BACK: case VK_RETURN: case VK_PRIOR: case VK_NEXT:
    case 'L': case 'F':
        menu.usingController = false;
        menu.controller.cancelNavigation();
        handleMenuKey(key);
        break;
    }
}

bool readController(VhPad& pad) {
    using ReadPad = BOOL (*)(VhPad*);
    static const auto read = reinterpret_cast<ReadPad>(
        GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "getPadState"));
    if (read) return read(&pad) != FALSE;
    // Older ViceHook builds can still read Xbox-compatible controllers through Windows.
    for (DWORD slot = 0; slot < XUSER_MAX_COUNT; ++slot) {
        XINPUT_STATE state{};
        if (XInputGetState(slot, &state) != ERROR_SUCCESS) continue;
        const auto& g = state.Gamepad;
        pad = {g.wButtons, g.bLeftTrigger, g.bRightTrigger, g.sThumbLX, g.sThumbLY, g.sThumbRX, g.sThumbRY};
        return true;
    }
    return false;
}

bool pollController(WORD openButton) {
    DWORD foregroundPid = 0;
    if (const HWND foreground = GetForegroundWindow()) GetWindowThreadProcessId(foreground, &foregroundPid);
    VhPad pad{};
    const bool available = foregroundPid == GetCurrentProcessId() && readController(pad);
    const bool favoriteRow = menu.open && menu.page != armoryPage &&
        canFavorite(visiblePage().rows[menu.selected].id);
    const auto action = menu.controller.update(GetTickCount64(), pad.buttons,
        pad.leftTrigger > 48 || pad.rightTrigger > 48, available, menu.open, openButton, favoriteRow);
    using Action = f8Pad::Action;
    static bool closingButtonHeld = false;
    if (!available || !(pad.buttons & f8Pad::close)) closingButtonHeld = false;
    if (action == Action::None) return closingButtonHeld;
    menu.usingController = true;
    switch (action) {
    case Action::Open: handleMenuKey(menuKey()); break;
    case Action::Close:
        handleMenuKey(menuKey());
        closingButtonHeld = true;
        break;
    case Action::Up: handleMenuKey(VK_UP); break;
    case Action::Down: handleMenuKey(VK_DOWN); break;
    case Action::Left: handleMenuKey(VK_LEFT); break;
    case Action::Right: handleMenuKey(VK_RIGHT); break;
    case Action::Previous: if (menu.subpage) back(); else changePage(-1); break;
    case Action::Next: changePage(); break;
    case Action::Confirm: handleMenuKey(VK_RETURN); break;
    case Action::Favorite: handleMenuKey('F'); break;
    case Action::None: break;
    }
    return closingButtonHeld;
}

bool canPlay(const Ped& ped) {
    return game::exists(ped) && !ENTITY::IS_ENTITY_DEAD(ped) &&
           !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() && CAM::IS_SCREEN_FADED_IN();
}

void applyHealth(const Ped& current) {
    if (protectedPed.valid() && (!menu.healthOn || protectedPed != current)) {
        if (game::exists(protectedPed)) {
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(protectedPed, previousDamageable);
        }
        protectedPed = {};
    }

    if (!menu.healthOn || !current.valid()) return;
    if (!protectedPed.valid()) {
        previousDamageable = ENTITY::GET_ENTITY_CAN_BE_DAMAGED(current);
        protectedPed = current;
    }
    ENTITY::SET_ENTITY_CAN_BE_DAMAGED(current, FALSE);
    const int maximum = ENTITY::GET_ENTITY_MAX_HEALTH(current, FALSE);
    if (maximum > 0 && ENTITY::GET_ENTITY_HEALTH(current) < maximum) {
        ENTITY::SET_ENTITY_HEALTH(current, maximum, Entity{}, FALSE, FALSE);
    }
}

void applyAmmo(const Ped& current) {
    if (ammoPed.valid() && (!menu.ammoOn || ammoPed != current)) {
        if (game::exists(ammoPed)) WEAPON::SET_PED_INFINITE_AMMO_CLIP(ammoPed, FALSE);
        ammoPed = {};
    }
    if (menu.ammoOn && current.valid()) {
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(current, TRUE);
        ammoPed = current;
    }
}

bool checkNatives() {
    // IDs match the wrappers in the bundled ViceHook SDK for Xbox Series 1.0.2.1.
    constexpr uint64_t ids[] = {
        0x6471F11FF69D8A77ull, 0xD1F0E9882BD42914ull, 0x18AFB44582A4E077ull,
        0xAD6886E212DF34E0ull, 0x0430B50DC8065BD9ull,
        0x0D0FFA028A20618Cull, 0x46F179E0F2F92ADDull, 0x158C3F087DC97878ull,
        0x742054EA53D89812ull, 0x494358BE0455E1F9ull, 0x92E8F3C3EA28A89Full
    };
    for (const uint64_t id : ids) {
        if (!nativeExists(id)) return false;
    }
    return true;
}

float menuHorizontalScale() {
    static float scale = 9.0f / 16.0f;
    static ULONGLONG nextRead = 0;
    const auto now = GetTickCount64();
    if (now < nextRead) return scale;
    nextRead = now + 250;
    const HWND window = GetForegroundWindow();
    DWORD process = 0;
    RECT client{};
    if (window && GetWindowThreadProcessId(window, &process) &&
        process == GetCurrentProcessId() && GetClientRect(window, &client) &&
        client.right > 0 && client.bottom > 0) {
        scale = (std::min)(1.0f, static_cast<float>(client.bottom) / client.right);
    }
    return scale;
}

bool profileAvailable() {
    return nativeExists(getCrimeScore) && nativeExists(setCrimeScore) &&
           nativeExists(getCrimeCondition) && nativeExists(setCrimeCondition);
}

int readProfile(int who) {
    const auto key = characterKeys[who];
    if (vh::invoke<int>(getCrimeCondition, key) == 3) return 4;
    if (nativeExists(getCrimeProfile)) {
        const int profile = vh::invoke<int>(getCrimeProfile, key);
        constexpr int values[] = {7, 5, 4, 2};
        for (int index = 0; index < 4; ++index) if (profile == values[index]) return index;
    }
    const float score = vh::invoke<float>(getCrimeScore, key);
    return score > -11.f ? 0 : score > -41.f ? 1 : score > -71.f ? 2 : 3;
}

void setProfile(int who, int choice) {
    if (!profileAvailable()) {
        report("Criminal profile unavailable");
        return;
    }
    const auto key = characterKeys[who];
    auto& snapshot = originalProfiles[who];
    if (!snapshot.saved) {
        const float score = vh::invoke<float>(getCrimeScore, key);
        if (std::isfinite(score) && score >= -100.f && score <= 10.f)
            snapshot = {true, score, vh::invoke<int>(getCrimeCondition, key)};
    }
    vh::invoke<void>(setCrimeCondition, key, choice == 4 ? 3 : 0);
    if (choice < 4) vh::invoke<void>(setCrimeScore, key, profileScores[choice]);
    menu.profile[who] = readProfile(who);
    report(util::fmt("%s: %s%s", who == 0 ? "Jason" : "Lucia",
                     profileNames[menu.profile[who]], menu.profile[who] == choice ? "" : " (unchanged)"));
}

bool focusAvailable() {
    return nativeExists(focusEnabled) && nativeExists(focusCharge);
}

void fillFocus(const Ped& ped) {
    menu.focusLocked = !PLAYER::IS_SPECIAL_ABILITY_ENABLED(ped, 0);
    if (!menu.focusLocked) PLAYER::VI_CHARGE_SPECIAL_ABILITY(ped, 0, 100.f, TRUE, FALSE);
}

void refreshAbilities(const Ped& ped) {
    if (menu.focusOn) fillFocus(ped);
    if (menu.staminaOn) PED::_RESTORE_PED_STAMINA(ped, 100.f);
}
Vehicle currentVehicle(const Ped& ped) {
    return ped.valid() && nativeExists(carNative) ? PED::GET_VEHICLE_PED_IS_USING(ped, FALSE) : Vehicle{};
}

void protectVehicle(const Vehicle& current) {
    if (protectedVehicle.valid() && (!menu.vehicleOn || protectedVehicle != current)) {
        if (game::exists(protectedVehicle)) {
            if (vehicleDamageable && nativeExists(invincibleNative)) ENTITY::SET_ENTITY_INVINCIBLE(protectedVehicle, FALSE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(protectedVehicle, vehicleDamageable);
            VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(protectedVehicle, vehicleTyresBurst);
        }
        protectedVehicle = {};
    }
    if (!menu.vehicleOn || !game::exists(current)) return;

    if (!protectedVehicle.valid()) {
        vehicleDamageable = ENTITY::GET_ENTITY_CAN_BE_DAMAGED(current);
        vehicleTyresBurst = VEHICLE::GET_VEHICLE_TYRES_CAN_BURST(current);
        protectedVehicle = current;
    }
    if (vehicleDamageable && nativeExists(invincibleNative)) ENTITY::SET_ENTITY_INVINCIBLE(current, TRUE);
    ENTITY::SET_ENTITY_CAN_BE_DAMAGED(current, FALSE);
    VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(current, FALSE);
}

bool readableArray(uint64_t address, size_t count) {
    if (address < 0x10000 || count > UINT64_MAX - address) return false;
    MEMORY_BASIC_INFORMATION memory{};
    for (uint64_t cursor = address; cursor < address + count;) {
        if (!VirtualQuery(reinterpret_cast<const void*>(cursor), &memory, sizeof(memory)) ||
            memory.State != MEM_COMMIT || memory.Protect & (PAGE_GUARD | PAGE_NOACCESS) ||
            !(memory.Protect & 0xEE)) return false;
        const auto end = reinterpret_cast<uint64_t>(memory.BaseAddress) + memory.RegionSize;
        if (end <= cursor) return false;
        cursor = end;
    }
    return true;
}

std::vector<Vector3> vehiclePositions(const Ped& player) {
    std::vector<Vector3> positions;
    const auto add = [&](const Vehicle& car) {
        if (game::exists(car)) positions.push_back(ENTITY::GET_ENTITY_COORDS(car, FALSE));
    };
    add(currentVehicle(player));
    add(lastSpawned);
    if (!nativeExists(0x05DEF27D30079634ull)) return positions;

    alignas(16) uint64_t buffer[8]{};
    PED::GET_PED_NEARBY_VEHICLES(player, reinterpret_cast<Any>(buffer));
    const auto address = buffer[0];
    if (!readableArray(address, 0x28)) return positions;
    const auto count = reinterpret_cast<const uint64_t*>(address)[2];
    if (count > 512 || !readableArray(address, 0x28 + count * sizeof(Vehicle))) return positions;
    const auto* entities = reinterpret_cast<const Vehicle*>(address + 0x28);
    for (uint64_t index = 0; index < count; ++index) add(entities[index]);
    return positions;
}

bool isClear(const Vector3& point, const std::vector<Vector3>& cars) {
    return std::none_of(cars.begin(), cars.end(), [&](const Vector3& car) {
        return std::fabs(car.z - point.z) < 3.f &&
               std::hypot(car.x - point.x, car.y - point.y) < 4.5f;
    });
}

bool groundAt(const Vector3& probe, float& height) {
    if (!nativeExists(0x9CE61954D5D63565ull)) return false;
    alignas(16) float ground[4]{}, normal[4]{};
    if (!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD({probe.x, probe.y, probe.z + 8.f},
            reinterpret_cast<Any>(ground), reinterpret_cast<Any>(normal))) return false;
    if (!std::isfinite(ground[0]) || std::fabs(ground[0] - probe.z) > 5.f) return false;
    height = ground[0];
    return true;
}

bool spawnPoint(const Ped& ped, Vector3& position, float& heading) {
    if (!nativeExists(0x4F1ED7B7E7660CD7ull) || !nativeExists(0x91D0AAF83DCF226Aull) ||
        !nativeExists(0x6C660BB25792A0F9ull)) return false;

    const auto cars = vehiclePositions(ped);
    const auto origin = ENTITY::GET_ENTITY_COORDS(ped, FALSE);
    heading = ENTITY::GET_ENTITY_HEADING(ped);
    for (const Vector3 offset : {Vector3{0.f, 8.f, 0.f}, Vector3{6.f, 9.f, 0.f},
                                 Vector3{-6.f, 9.f, 0.f}, Vector3{0.f, 16.f, 0.f},
                                 Vector3{9.f, 2.f, 0.f}, Vector3{-9.f, 2.f, 0.f},
                                 Vector3{0.f, -8.f, 0.f}}) {
        const auto probe = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, offset);
        if (nativeExists(0x34DBCCABDC3002B3ull)) {
            alignas(16) float node[8]{}, angle[4]{};
            if (PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(probe, reinterpret_cast<Any>(node),
                    reinterpret_cast<Any>(angle), 1, 3.f, FALSE)) {
                const Vector3 road{node[0], node[1], node[2] + 0.6f};
                const float distance = std::hypot(road.x - origin.x, road.y - origin.y);
                if (distance > 5.f && distance < 38.f && std::fabs(road.z - origin.z) < 6.f &&
                    std::isfinite(angle[0]) && isClear(road, cars)) {
                    position = road;
                    heading = std::fabs(angle[0]) > 6.3f ? angle[0] * 0.017453293f : angle[0];
                    return true;
                }
            }
        }
        float ground = 0;
        if (groundAt(probe, ground) && isClear({probe.x, probe.y, ground}, cars)) {
            position = {probe.x, probe.y, ground + 0.6f};
            return true;
        }
    }
    return false;
}

Vehicle summonModel(const Ped& ped, uint64_t model, const char* label) {
    Vector3 pos{};
    float heading = 0;
    if (!spawnPoint(ped, pos, heading)) {
        report("No usable road or clear ground near the player");
        return {};
    }
    Vehicle result{};
    std::string why;
    if (!vspawn::vehicle(model, pos, heading, &result, &why) &&
        !spawnVehicle(model, pos, heading, &result)) {
        util::log("Vice City Trainer: %s spawn failed: %s", label, why.c_str());
        report("Vehicle spawn rejected; see ViceHook.log");
        return {};
    }
    if (!game::exists(result)) { report("Could not confirm the car spawned"); return {}; }
    lastSpawned = result;
    lastSpawnedPreset = 0;
    if (nativeExists(0x37B27ED0E86B4B03ull)) ENTITY::SET_ENTITY_VISIBLE(result, TRUE);
    if (nativeExists(0xFE1F80AD8D9CCCDAull)) VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(result, FALSE, 0, FALSE);
    return result;
}

bool summonCar(const Ped& ped, const CarChoice& choice) {
    const Vehicle car = summonModel(ped, util::modelKey(choice.model), choice.label);
    if (!car.valid()) return false;
    if (choice.preset) {
        if (!vpresets::applyKeepingBody(car, choice.preset)) {
            report("Base car spawned; custom preset unavailable");
            return true;
        }
        lastSpawnedPreset = choice.preset;
    }
    report(util::fmt(tr("%s spawned"), choice.label));
    return true;
}

bool boatSpawnPoint(const Ped& ped, Vector3& position, float& heading) {
    if (!nativeExists(0x5D9D3FC0230C96F5ull) || !nativeExists(0x4F1ED7B7E7660CD7ull) ||
        !nativeExists(0x91D0AAF83DCF226Aull) || !nativeExists(0x6C660BB25792A0F9ull)) return false;

    const auto origin = ENTITY::GET_ENTITY_COORDS(ped, FALSE);
    heading = ENTITY::GET_ENTITY_HEADING(ped);
    const auto vehicles = vehiclePositions(ped);
    const auto waterAt = [](Vector3 probe, float& height) {
        alignas(16) float surface[4]{};
        if (!WATER::GET_WATER_HEIGHT_NO_WAVES(probe, reinterpret_cast<Any>(surface)) ||
            !std::isfinite(surface[0])) return false;
        height = surface[0];
        return true;
    };
    const auto deepEnough = [](float x, float y, float water) {
        float bottom = 0.f;
        return !groundAt({x, y, water}, bottom) || bottom < water - 0.8f;
    };
    constexpr Vector3 offsets[] = {{0.f, 10.f, 0.f}, {8.f, 12.f, 0.f}, {-8.f, 12.f, 0.f},
                                   {0.f, 20.f, 0.f}, {16.f, 4.f, 0.f}, {-16.f, 4.f, 0.f}, {0.f, -12.f, 0.f}};
    constexpr Vector3 footprint[] = {{4.f, 0.f, 0.f}, {-4.f, 0.f, 0.f}, {0.f, 4.f, 0.f}, {0.f, -4.f, 0.f}};
    for (const auto& offset : offsets) {
        auto probe = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, offset);
        probe.z = origin.z + 3.f;
        float water = 0.f;
        if (!waterAt(probe, water) || std::fabs(water - origin.z) > 6.f || !deepEnough(probe.x, probe.y, water) ||
            !isClear({probe.x, probe.y, water}, vehicles)) continue;
        const bool clearWater = std::all_of(std::begin(footprint), std::end(footprint), [&](const Vector3& corner) {
            float height = 0.f;
            return waterAt({probe.x + corner.x, probe.y + corner.y, water + 3.f}, height) &&
                   std::fabs(height - water) < 1.f && deepEnough(probe.x + corner.x, probe.y + corner.y, height) &&
                   isClear({probe.x + corner.x, probe.y + corner.y, water}, vehicles);
        });
        if (clearWater) {
            position = {probe.x, probe.y, water + 0.35f};
            return true;
        }
    }
    return false;
}

Vehicle summonWatercraft(const Ped& ped, uint64_t model) {
    if (!nativeExists(0xA48BC4EA86630383ull) || !game::modelIsBoat(model)) {
        report("Boat model unavailable in this build");
        return {};
    }
    Vector3 position{};
    float heading = 0.f;
    if (!boatSpawnPoint(ped, position, heading)) {
        report("Face open water near the shore to spawn a boat");
        return {};
    }
    if (!game::loadModel(model, 5000)) {
        game::releaseModel(model);
        report("Boat model could not be loaded");
        return {};
    }
    Vehicle result{};
    const bool spawned = game::me() == ped && canPlay(ped) &&
        boatSpawnPoint(ped, position, heading) && game::createVehicle(model, position, heading, &result);
    game::releaseModel(model);
    if (!spawned || !game::exists(result)) {
        report("Boat spawn could not be completed");
        return {};
    }
    lastSpawned = result;
    lastSpawnedPreset = 0;
    return result;
}

bool summonBoat(const Ped& ped, const CarChoice& choice) {
    if (!summonWatercraft(ped, util::modelKey(choice.model)).valid()) return false;
    report(util::fmt(tr("%s spawned"), choice.label));
    return true;
}

bool aircraftSpawnPoint(const Ped& ped, const AircraftChoice& model, Vector3& position, float& heading) {
    if (!nativeExists(0x4F1ED7B7E7660CD7ull) || !nativeExists(0x91D0AAF83DCF226Aull) ||
        !nativeExists(0x6C660BB25792A0F9ull)) return false;
    heading = ENTITY::GET_ENTITY_HEADING(ped);
    if (!std::isfinite(heading)) return false;

    const auto traffic = vehiclePositions(ped);
    const float width = model.halfWidth + 1.5f, length = model.halfLength + 1.5f;
    const float clearance = std::hypot(width, length) + 5.f;
    const float forward = length + 8.f;
    const float side = width + 9.f;

    for (const Vector3 local : {Vector3{0.f, forward, 0.f}, Vector3{side, forward, 0.f},
                               Vector3{-side, forward, 0.f}, Vector3{0.f, forward + 16.f, 0.f},
                               Vector3{side, 0.f, 0.f}, Vector3{-side, 0.f, 0.f},
                               Vector3{0.f, -forward, 0.f}}) {
        const auto center = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, local);
        float ground = 0.f;
        if (!groundAt(center, ground)) continue;
        const bool occupied = std::any_of(traffic.begin(), traffic.end(), [&](const Vector3& vehicle) {
            return std::fabs(vehicle.z - ground) < 7.f &&
                   std::hypot(vehicle.x - center.x, vehicle.y - center.y) < clearance;
        });
        if (occupied) continue;

        bool level = true;
        for (const Vector3 point : {Vector3{-width, -length, 0.f}, Vector3{0.f, -length, 0.f}, Vector3{width, -length, 0.f},
                                    Vector3{-width, 0.f, 0.f}, Vector3{width, 0.f, 0.f},
                                    Vector3{-width, length, 0.f}, Vector3{0.f, length, 0.f}, Vector3{width, length, 0.f}}) {
            const auto corner = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, {local.x + point.x, local.y + point.y, 0.f});
            float sample = 0.f;
            if (!groundAt(corner, sample) || std::fabs(sample - ground) > 1.5f) {
                level = false;
                break;
            }
        }
        if (!level) continue;
        position = {center.x, center.y, ground + model.baseHeight + 0.3f};
        return true;
    }
    return false;
}

void summonAircraft(const Ped& ped, const AircraftChoice& choice) {
    if (currentVehicle(ped).valid()) {
        report("Get out of the vehicle to spawn aircraft");
        return;
    }
    const auto model = util::modelKey(choice.model);
    if (!game::modelIsVehicle(model) && !game::modelValid(model)) {
        util::log("Vice City Trainer: aircraft model %s unavailable", choice.model);
        report("Aircraft model unavailable in this build");
        return;
    }

    const bool streamed = game::loadModel(model, 5000);
    if (!streamed) {
        game::releaseModel(model);
        report("Aircraft model could not be loaded");
        return;
    }
    Vector3 position{};
    float heading = 0.f;
    if (game::me() != ped || !canPlay(ped) || currentVehicle(ped).valid() ||
        !aircraftSpawnPoint(ped, choice, position, heading)) {
        game::releaseModel(model);
        report("Move to open, level ground to spawn aircraft");
        return;
    }
    Vehicle result{};
    const bool spawned = game::createVehicle(model, position, heading, &result);
    game::releaseModel(model);
    if (!spawned || !game::exists(result)) {
        report("Aircraft spawn rejected; see ViceHook.log");
        return;
    }
    lastSpawned = result;
    lastSpawnedPreset = 0;
    if (nativeExists(0xFE1F80AD8D9CCCDAull)) VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(result, FALSE, 0, FALSE);
    report(util::fmt(tr("%s spawned"), choice.label));
}

void garageAction(Option option, int choice, const Ped& ped) {
    using trainerGarage::Result;
    if (option == Option::RegisterCar) {
        const Vehicle v = currentVehicle(ped);
        if (!game::exists(v)) { report("Get into a vehicle first"); return; }
        int slot = -1;
        switch (trainerGarage::save(v, v == lastSpawned ? lastSpawnedPreset : 0, &slot)) {
        case Result::Saved: report(util::fmt(tr("Saved to trainer garage slot %d"), slot + 1)); break;
        case Result::AlreadySaved: report(util::fmt(tr("Car already saved in slot %d"), slot + 1)); break;
        case Result::Full: report("Trainer garage full. Clear a slot first."); break;
        case Result::WriteFailed: report("Could not write trainer garage data"); break;
        default: report("Could not read the current car"); break;
        }
        return;
    }
    const auto saved = trainerGarage::get(choice);
    if (!saved.model) { report("Trainer garage slot is empty"); return; }
    if (option == Option::RemoveSavedCar) {
        if (trainerGarage::remove(choice) == Result::Saved) report("Trainer garage slot cleared");
        else report("Could not write trainer garage data");
        return;
    }
    const bool boat = nativeExists(0xA48BC4EA86630383ull) && game::modelIsBoat(saved.model);
    const Vehicle v = boat ? summonWatercraft(ped, saved.model) :
        summonModel(ped, saved.model, saved.setup.name.c_str());
    if (!v.valid()) return;
    bool presetOk = true;
    if (saved.setup.preset) {
        presetOk = vpresets::applyKeepingBody(v, saved.setup.preset);
        if (presetOk) lastSpawnedPreset = saved.setup.preset;
    } else if (!saved.setup.items.empty()) {
        const auto parts = vpresets::items(v);
        if (!std::is_permutation(parts.begin(), parts.end(), saved.setup.items.begin(), saved.setup.items.end())) {
            std::vector<uint32_t> safe;
            for (const auto preset : saved.setup.presets)
                if (!vpresets::bodyless(preset)) safe.push_back(preset);
            lastSpawnedPreset = vpresets::matchParts(v, safe, saved.setup.items);
            presetOk = lastSpawnedPreset != 0;
            if (!presetOk && !safe.empty()) vpresets::applyKeepingBody(v, safe.front());
        }
    }
    const bool paintOk = vcustom::restorePaint(v, saved.paint);
    report(presetOk && paintOk ? "Registered car spawned" : "Car spawned; some custom parts could not be restored");
}

bool controlsStory(const Ped& ped, uint32_t character) {
    if (nativeExists(0xCFF4391AEED220A9ull) && nativeExists(0x9351E011CE38F58Eull)) {
        const Entity record = PERSCHAR::VI_GET_PERSISTENT_CHARACTER(character);
        if (record.valid() && PERSCHAR::_GET_PERSCHAR_PED_INDEX(record) == ped) return true;
    }
    if (nativeExists(0xC2AFEF69CD5E1C47ull) && nativeExists(0xE14D40F7F7B2B95Dull)) {
        const Entity record = PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(ped);
        if (record.valid()) {
            const auto key = static_cast<uint32_t>(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(record));
            if (key == character) return true;
            util::log("Vodka Trainer: active character record = %08X", key);
        }
    }
    return false;
}

void addPocketCash(const Ped& ped, int64_t amount) {
    int64_t before = 0, after = 0;
    const auto result = wallet::credit(ped, amount, &before, &after);
    if (result == wallet::Result::Ok) {
        report(util::fmt(tr("Cash added: $%lld. Wallet: $%lld"),
                         static_cast<long long>(after - before), static_cast<long long>(after)));
    } else if (result == wallet::Result::AtLimit) {
        report("Cash bag full");
    } else {
        report(util::fmt(tr("Cash: %s"), wallet::text(result)));
    }
}

void refillUnlimitedCash(ULONGLONG now) {
    if (!menu.cashOn || now < menu.nextCash) return;
    menu.nextCash = now + 500;
    const auto ped = game::me();
    if (!canPlay(ped)) return;

    switch (const auto result = wallet::credit(ped, wallet::kWalletCap)) {
    case wallet::Result::Ok:
    case wallet::Result::AtLimit:
        break;
    case wallet::Result::NotReady:
    case wallet::Result::NoPlayer:
    case wallet::Result::NoOwnWallet:
    case wallet::Result::Unconfirmed:
        menu.nextCash = GetTickCount64() + 1500;
        break;
    default:
        menu.cashOn = false;
        report(util::fmt(tr("Cash paused: %s"), wallet::text(result)));
    }
}

constexpr uint32_t jasonRecord = 0x072B3FF4u;
constexpr uint64_t getStoryPlayer = 0x6BB683FC651CCE47ull;
constexpr uint64_t getPlayerIndex = 0x26A8372BB81C7A4Full;
constexpr uint64_t getAttrSlot = 0x0CDE8ACB5D22736Dull;
constexpr uint64_t readAttribute = 0x5BEA2E0B99571F5Aull;
constexpr uint64_t setAttribute = 0xC9441974E6FA0BD7ull;
constexpr uint64_t statValid = 0xE368BC003B701E68ull;
constexpr uint64_t statGetInt = 0x37FD10C1898043D5ull;
constexpr uint64_t statSetInt = 0x6A19A1115B220A20ull;

struct Attribute { int id; int full; };
struct FitnessSpec {
    const char* name;
    std::array<Attribute, 4> ranks;
    int count;
    uint32_t phoneKey;
};

constexpr FitnessSpec fitness[] = {
    {"Body weight", {{{14, 100}}}, 1, 0},
    {"Muscle mass", {{{29, 100}}}, 1, 0},
    {"Strength", {{{19, 10}, {2, 25}, {32, 100}, {26, 100}}}, 4, 0xBA36579Au},
    {"Cardio", {{{1, 10}, {31, 100}, {25, 100}}}, 3, 0x151FA137u},
    {"Focus", {{{3, 100}, {33, 100}, {27, 100}}}, 3, 0xE391E9E5u}
};

uint32_t activeStoryCharacter() {
    if (!nativeExists(getStoryPlayer) || !nativeExists(getPlayerIndex)) return 0;
    const auto key = static_cast<uint32_t>(PLAYER::VI_GET_PLAYER_CHARACTER_HASH(PLAYER::GET_PLAYER_INDEX()));
    return key == jasonRecord || key == luciaRecord ? key : 0;
}

bool fitnessReady(uint32_t key, int& slot) {
    if (!key || !nativeExists(getAttrSlot) || !nativeExists(readAttribute) || !nativeExists(setAttribute)) return false;
    slot = vh::invoke<int>(getAttrSlot, key);
    return slot >= 0;
}

struct alignas(16) FitnessStat {
    uint32_t base = 0x29BF0DEEu;
    uint32_t item;
    uint32_t scope;
    uint32_t flags = UINT32_MAX;
};
FitnessStat phoneStat(uint32_t character, uint32_t item) {
    return {0x29BF0DEEu, item, character == luciaRecord ? 0xB3634B85u : 0x25350E5Cu, UINT32_MAX};
}

bool readPhoneLevel(const FitnessStat& stat, int& value) {
    if (!stat.item || !nativeExists(statValid) || !nativeExists(statGetInt)) return false;
    alignas(16) int result[4]{};
    const auto id = reinterpret_cast<Any>(&stat);
    if (!STATS::STAT_ID_IS_VALID(id) || !STATS::STAT_ID_GET_INT(id, reinterpret_cast<Any>(result))) return false;
    value = result[0];
    return value >= 0 && value <= 4;
}

void readFitness(int slot, uint32_t character) {
    for (int index = 0; index < static_cast<int>(std::size(fitness)); ++index) {
        const auto& spec = fitness[index];
        const Attribute first = spec.ranks[0];
        const int rank = vh::invoke<int>(readAttribute, slot, first.id);
        const int percent = (std::clamp(rank, 0, first.full) * 100 + first.full / 2) / first.full;
        int level = 0;
        if (index < 2) menu.fitnessValues[index] = percent;
        else if (readPhoneLevel(phoneStat(character, spec.phoneKey), level)) menu.fitnessValues[index] = std::clamp(level, 1, 4);
        else menu.fitnessValues[index] = std::clamp((percent + 12) / 25, 1, 4);
    }
}

void adjustFitness(int index, int value) {
    const auto key = activeStoryCharacter();
    int slot = 0;
    if (!fitnessReady(key, slot)) { report("Fitness stats unavailable for the current character"); return; }

    const FitnessSpec& spec = fitness[index];
    auto& snapshot = originalFitness[key == jasonRecord ? 1 : 0][index];
    if (!snapshot.saved) {
        for (int i = 0; i < spec.count; ++i) {
            const int rank = vh::invoke<int>(readAttribute, slot, spec.ranks[i].id);
            if (rank >= 0 && rank <= spec.ranks[i].full) snapshot.ranks[i] = rank;
        }
        int phoneLevel = -1;
        if (spec.phoneKey && readPhoneLevel(phoneStat(key, spec.phoneKey), phoneLevel)) snapshot.phoneLevel = phoneLevel;
        snapshot.saved = true;
    }
    const int percent = index < 2 ? std::clamp(value, 0, 100) : std::clamp(value, 1, 4) * 25;
    int matched = 0;
    for (int i = 0; i < spec.count; ++i) {
        const auto& rank = spec.ranks[i];
        const int points = (rank.full * percent + 50) / 100;
        vh::invoke<void>(setAttribute, slot, rank.id, points);
        if (vh::invoke<int>(readAttribute, slot, rank.id) == points) ++matched;
    }
    if (!matched) { report(util::fmt("%s: change not confirmed", spec.name)); return; }
    if (index < 2) {
        report(util::fmt("%s set to %d%%", spec.name, percent));
        return;
    }
    const auto phone = phoneStat(key, spec.phoneKey);
    int level = 0;
    const int target = percent / 25;
    const bool ready = readPhoneLevel(phone, level);
    if (ready && level != target && nativeExists(statSetInt)) {
        STATS::STAT_ID_SET_INT(reinterpret_cast<Any>(&phone), target);
    }
    const bool phoneUpdated = ready && readPhoneLevel(phone, level) && level == target;
    util::log("Vice City Trainer: %s attributes %d/%d matched, app level %d wanted %d",
              spec.name, matched, spec.count, ready ? level : -1, target);
    if (phoneUpdated && matched == spec.count) report(util::fmt("%s level %d/4", spec.name, target));
    else if (phoneUpdated) report(util::fmt("%s level %d/4; some ranks unchanged", spec.name, target));
    else report(util::fmt("%s: %d/%d ranks set; phone level unconfirmed", spec.name, matched, spec.count));
}

void applyLuciaLook(const Ped& ped, const luciaLooks::Choice& choice, Option mode) {
    const uint32_t current = activeStoryCharacter();
    if (current ? current != luciaRecord : !controlsStory(ped, luciaRecord)) {
        report(util::fmt(tr("Play as %s first"), tr("Lucia")));
        return;
    }
    if (jobs::busy()) { report("A wardrobe job is still running"); return; }
    if (game::npcSwitchBlocked()) { report("Enter free roam first"); return; }
    const auto donor = util::modelKey(choice.model);
    const bool undress = mode == Option::NakedMandy;
    const bool active = wearlook::active() && wearlook::model() == donor;
    if (!active || !undress) {
        if (!undress) wearlook::clearUndressed();
        std::string why;
        if (wearlook::start(donor, 0, &why) != 1) {
            report(why.empty() ? "Could not apply this appearance" : why);
            return;
        }
    }

    if (undress) {
        std::string status;
        wearlook::undress(donor, &status);
        report(status);
    } else if (mode == Option::SwimsuitDancer) {
        constexpr uint32_t blackSwimsuit = 0x3EF32E7Du; // Basic Swimsuit, Black
        const auto required = metaped::appearanceMask(ped);
        const bool equipped = wardrobe::applyShopOutfit(ped, {blackSwimsuit}) == 1 &&
            metaped::stableAppearance(ped, required);
        const auto result = equipped && game::me() == ped
            ? metaped::strip(ped, false, metaped::StripMode::SwimsuitOnly) : metaped::StripResult{};
        if (game::me() != ped) {
            report("Clothing change interrupted");
        } else if (!result.ok || !result.baseKept || !metaped::stableAppearance(ped, required)) {
            std::string reason;
            if (wearlook::restoreCurrentLook(&reason, true)) report("Swimsuit could not be confirmed. Lucia's look restored");
            else report("Use Fix Game to restore Lucia's look");
        } else {
            report("Swimsuit-only look applied");
        }
    } else {
        report(util::fmt(tr("%s's look applied to %s"), tr(choice.label), tr("Lucia")));
    }
}

void stripLucia(const Ped& ped) {
    const uint32_t current = activeStoryCharacter();
    if (current ? current != luciaRecord : !controlsStory(ped, luciaRecord)) {
        report("Play as Lucia first");
        return;
    }
    if (game::transformed() || wearlook::active() || wearlook::recoveryCurrent()) {
        report("Restore Lucia's original appearance first");
        return;
    }
    if (jobs::busy() || game::npcSwitchBlocked()) {
        report("Enter free roam first");
        return;
    }
    std::vector<uint32_t> categories;
    if (!metaped::read(ped, &categories, nullptr) || !metaped::hasBody(categories) ||
        !metaped::renderableStoryAppearance(ped)) {
        report("Could not verify Lucia's base body");
        return;
    }
    const auto required = metaped::appearanceMask(categories);
    const auto result = metaped::strip(ped, false);
    if (game::me() != ped) {
        report("Clothing change interrupted");
    } else if (!result.baseKept || !metaped::stableAppearance(ped, required)) {
        std::string reason;
        if (wearlook::restoreCurrentLook(&reason, true)) report("Restored Lucia's look");
        else report("Use Fix Game to restore Lucia's look");
    } else if (!result.ok) {
        report("Could not verify the outfit change");
    } else {
        report(result.returned.empty() && result.leftOn.empty() ? "Lucia's clothes removed" : "Some clothing stayed on");
    }
}

int protagonistIndex(uint32_t key) {
    return key == jasonRecord ? 1 : key == luciaRecord ? 0 : -1;
}

bool wantedAvailable() {
    return nativeExists(0xF6740262543ACD06ull) && nativeExists(0x6D738559B1B46693ull) &&
           nativeExists(0x88C97E5E37D82C5Full) && nativeExists(0x1D4867B52FB3052Eull);
}

int wantedTarget(int level) {
    return std::clamp(level, 0, std::clamp(PLAYER::GET_MAX_WANTED_LEVEL(), 0, 5));
}

bool changeWanted(const Ped& p, int level, bool remember) {
    if (!wantedAvailable() || !canPlay(p)) return false;
    const int before = PLAYER::GET_PLAYER_WANTED_LEVEL(p);
    if (before == level) return true;
    const int who = protagonistIndex(activeStoryCharacter());
    if (remember && who >= 0 && originalWanted[who] < 0 && before >= 0 && before <= 6) originalWanted[who] = before;
    PLAYER::CLEAR_PLAYER_WANTED_LEVEL(p);
    if (level > 0) PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(p, level);
    return true;
}

constexpr uint64_t policeIgnoreNative = 0x3CDC5451252F7504ull;

void stopPoliceIgnore() {
    menu.heatPending = false;
    if (game::exists(menu.policeIgnored) && nativeExists(policeIgnoreNative)) {
        PLAYER::SET_POLICE_IGNORE_PLAYER(menu.policeIgnored, FALSE);
    }
    menu.policeIgnored = {};
}

void clearManualHeat(const Ped& ped) {
    if (menu.manualHeatPed != ped) {
        menu.manualHeatPed = {};
        return;
    }
    if (wantedAvailable() && canPlay(ped) && !jobs::busy() && PLAYER::GET_PLAYER_WANTED_LEVEL(ped) == 0 &&
        heat::clearHeat([ped] {
            return game::me() == ped && canPlay(ped) && PLAYER::GET_PLAYER_WANTED_LEVEL(ped) == 0;
        })) {
        menu.manualHeatPed = {};
    }
}

void maintainWantedLock(const Ped& ped) {
    if (!menu.wantedLock || !wantedAvailable() || !canPlay(ped)) return;
    if (menu.lockedWanted != 0) {
        stopPoliceIgnore();
        changeWanted(ped, wantedTarget(menu.lockedWanted), true);
        return;
    }

    const bool newPed = menu.policeIgnored != ped;
    if (newPed) stopPoliceIgnore();
    if (nativeExists(policeIgnoreNative)) {
        PLAYER::SET_POLICE_IGNORE_PLAYER(ped, TRUE);
        menu.policeIgnored = ped;
    }
    menu.heatPending |= newPed || PLAYER::GET_PLAYER_WANTED_LEVEL(ped) > 0;
    changeWanted(ped, 0, true);

    // Search only after enabling the lock, taking control of a new ped, or seeing new wanted stars.
    if (menu.heatPending && !jobs::busy() && PLAYER::GET_PLAYER_WANTED_LEVEL(ped) == 0 &&
        heat::clearHeat([ped] {
            return menu.wantedLock && menu.lockedWanted == 0 && game::me() == ped && canPlay(ped);
        })) {
        menu.heatPending = false;
    }
}

bool restoreSavedStats() {
    bool verified = true;
    for (int who = 0; who < 2; ++who) {
        auto& profile = originalProfiles[who];
        if (profile.saved) {
            if (profileAvailable()) {
                const auto key = characterKeys[who];
                vh::invoke<void>(setCrimeScore, key, profile.score);
                vh::invoke<void>(setCrimeCondition, key, profile.condition);
                if (std::fabs(vh::invoke<float>(getCrimeScore, key) - profile.score) < 0.1f &&
                    vh::invoke<int>(getCrimeCondition, key) == profile.condition) {
                    profile.saved = false;
                } else verified = false;
            } else verified = false;
        }

        const auto key = who == 1 ? jasonRecord : luciaRecord;
        int slot = 0;
        for (size_t stat = 0; stat < std::size(fitness); ++stat) {
            auto& snapshot = originalFitness[who][stat];
            if (!snapshot.saved) continue;
            if (!fitnessReady(key, slot)) { verified = false; continue; }

            const auto& spec = fitness[stat];
            bool complete = true;
            for (int i = 0; i < spec.count; ++i) {
                if (snapshot.ranks[i] < 0) continue;
                vh::invoke<void>(setAttribute, slot, spec.ranks[i].id, snapshot.ranks[i]);
                if (vh::invoke<int>(readAttribute, slot, spec.ranks[i].id) != snapshot.ranks[i]) complete = false;
            }
            if (snapshot.phoneLevel >= 0) {
                const auto phone = phoneStat(key, spec.phoneKey);
                int current = -1;
                if (readPhoneLevel(phone, current) && current != snapshot.phoneLevel && nativeExists(statSetInt)) {
                    STATS::STAT_ID_SET_INT(reinterpret_cast<Any>(&phone), snapshot.phoneLevel);
                }
                if (!readPhoneLevel(phone, current) || current != snapshot.phoneLevel) complete = false;
            }
            if (complete) snapshot.saved = false;
            else verified = false;
        }
    }

    if (originalRelationship >= 0.f) {
        if (relation::setForTrainer(static_cast<int>(std::lround(originalRelationship))) &&
            std::fabs(relation::current() - originalRelationship) < 0.5f) originalRelationship = -1.f;
        else verified = false;
    }
    return verified;
}

bool readyForFixGame(const Ped& p) {
    return game::me() == p && canPlay(p) && CAM::IS_GAMEPLAY_CAM_RENDERING() &&
        !CAM::IS_SCREEN_FADING_OUT() && !CAM::IS_SCREEN_FADING_IN() &&
        !jobs::busy() && !currentVehicle(p).valid();
}

void finishFixGame(const Ped& p, Option action) {
    if (action == Option::RepairJason) {
        std::string why;
        if (wearlook::repairJasonAppearance(&why)) {
            report("Jason's live appearance restored");
        } else {
            util::log("Repair Jason: %s", why.c_str());
            if (!readyForFixGame(game::me())) {
                menu.repairPending = action;
                report("Fix Game queued. Resume gameplay on foot.");
            } else report(why.empty() ? "Could not restore the original look" : why);
        }
        return;
    }
    const int who = protagonistIndex(activeStoryCharacter());
    if (wantedAvailable() && who >= 0 && originalWanted[who] >= 0 &&
        originalWanted[who] <= wantedTarget(5) && changeWanted(p, originalWanted[who], false)) {
        originalWanted[who] = -1;
    }
    const bool stats = restoreSavedStats();
    std::string why;
    if (!wearlook::restoreBothLooks(&why)) {
        util::log("Fix Game: %s", why.c_str());
        if (!readyForFixGame(game::me())) {
            menu.repairPending = action;
            report("Fix Game queued. Resume gameplay on foot.");
            return;
        }
        report(why.empty() ? "Could not restore the original look" : why);
    } else {
        report(stats ? "Jason and Lucia restored. Money kept."
                     : "Both appearances restored. Some stats could not be verified.");
    }
}

void fixGame(const Ped& p, Option action) {
    menu.appearanceTools = false;
    if (menu.page == outfitPage) menu.selected = 0;
    if (action == Option::FixGame) {
        menu.healthOn = menu.ammoOn = menu.focusOn = menu.staminaOn = menu.vehicleOn = false;
        menu.wantedLock = false;
        stopPoliceIgnore();
        menu.manualHeatPed = {};
        menu.profileLoaded = menu.fitnessLoaded = false;
        vtrackers::cancelPending();
        applyHealth({});
        applyAmmo({});
        protectVehicle({});
    }
    wearlook::stopLookChanges();
    if (!readyForFixGame(p)) {
        menu.repairPending = action;
        report("Fix Game queued. Resume gameplay on foot.");
    } else {
        menu.repairPending = Option::None;
        finishFixGame(p, action);
    }
}

void perform(Option option, int choice, const Ped& ped) {
    switch (option) {
    case Option::ToggleFavorite:
        if (choice >= 0 && choice < garageCatalogSize) toggleFavorite(choice);
        return;
    case Option::StoryBrowse:
        if (!storySaves::browse(menu.persian)) report("Could not open the save ZIP picker");
        return;
    case Option::StoryQueue: {
        const auto& saves = storySaves::entries();
        if (saves.empty()) report("Choose a save ZIP first");
        else if (!storySaves::queue(saves[menu.storySave])) report("Save already queued or import in progress");
        return;
    }
    case Option::StorySources: {
        const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open",
            chapterUrls[menu.storyChapter], nullptr, nullptr, SW_SHOWNORMAL));
        if (result <= 32) report("Could not open the story save guide");
        return;
    }
    case Option::StoryResult:
        report(storySaves::lastResult());
        return;
    case Option::FixGame:
    case Option::RepairJason: fixGame(ped, option); return;
    case Option::AppearanceTools:
        if (menu.repairPending != Option::None) {
            report("Fix Game queued. Resume gameplay on foot.");
            return;
        }
        menu.appearanceTools = !menu.appearanceTools;
        if (!menu.appearanceTools) {
            wearlook::stopLookChanges();
            report("Character appearance tools disabled");
        } else {
            report("Manual character appearance tools enabled for this session");
        }
        return;
    case Option::Health: menu.healthOn = !menu.healthOn; return;
    case Option::Ammo: menu.ammoOn = !menu.ammoOn; return;
    case Option::Focus:
        if (focusAvailable()) {
            menu.focusOn = !menu.focusOn;
            menu.focusLocked = menu.focusOn && canPlay(ped) && !PLAYER::IS_SPECIAL_ABILITY_ENABLED(ped, 0);
        }
        else report("Focus unavailable");
        return;
    case Option::Stamina:
        if (nativeExists(staminaNative)) menu.staminaOn = !menu.staminaOn;
        else report("Stamina unavailable");
        return;
    case Option::VehicleGod:
        if (nativeExists(carNative) && nativeExists(tyresGet) && nativeExists(tyresSet)) menu.vehicleOn = !menu.vehicleOn;
        else report("Vehicle protection unavailable");
        return;
    case Option::WantedLock:
        if (menu.wantedLock) {
            menu.wantedLock = false;
            stopPoliceIgnore();
            report("Wanted lock disabled");
            return;
        }
        break;
    case Option::Cash:
        menu.cashOn = !menu.cashOn;
        menu.nextCash = 0;
        return;
    default: break;
    }
    if (!menu.appearanceTools && (option == Option::WearMandy || option == Option::NakedMandy ||
                                  option == Option::WearLuciaLook || option == Option::SwimsuitDancer ||
                                  option == Option::NakedLucia)) return;
    const bool garageSpawn = option == Option::SpawnSport || option == Option::SpawnBoat ||
        option == Option::SpawnFavorite || option == Option::SpawnLastGarageVehicle;
    if (garageSpawn && choice < 0) {
        report(option == Option::SpawnFavorite ? "No favorite vehicles yet" : "No sport build or boat spawned yet");
        return;
    }
    if (!canPlay(ped)) { report("Enter free roam first"); return; }
    if (garageSpawn) {
        if (choice >= garageCatalogSize) return;
        const auto& model = garageChoice(choice);
        const bool spawned = choice < sportCount ? summonCar(ped, model) : summonBoat(ped, model);
        if (spawned) menu.lastGarageVehicle = choice;
        return;
    }
    const int vehicle = vehicleGroup(option);
    if (vehicle >= 0) {
        const auto& group = vehicleGroups[vehicle];
        if (choice < 0 || choice >= group.count) return;
        summonCar(ped, group.choices[choice]);
        return;
    }
    if (option == Option::AddWeapon) {
        switch (weapons::addFromCatalog(ped, menu.pendingWeapon)) {
        case weapons::AddResult::Added: report("Weapon added"); break;
        case weapons::AddResult::AlreadyOwned: report("Weapon already in inventory"); break;
        case weapons::AddResult::Unavailable: report("Weapon unavailable or inventory full"); break;
        }
        return;
    }
    const int stat = fitnessIndex(option);
    if (stat >= 0) {
        if (menu.fitnessLoaded && activeStoryCharacter() == menu.fitnessCharacter) adjustFitness(stat, choice);
        else report("Open Fitness while playing as Jason or Lucia");
        return;
    }

    switch (option) {
    case Option::Jason: setProfile(0, choice); break;
    case Option::Lucia: setProfile(1, choice); break;
    case Option::SpawnHelicopter:
    case Option::SpawnPlane:
    case Option::SpawnMilitaryAircraft: {
        const auto& group = aircraftGroups[aircraftGroup(option)];
        if (choice >= 0 && choice < group.count) summonAircraft(ped, group.models[choice]);
        break;
    }
    case Option::NakedLucia: stripLucia(ped); break;
    case Option::WearMandy:
    case Option::NakedMandy:
        applyLuciaLook(ped, luciaLooks::mandy, option);
        break;
    case Option::WearLuciaLook:
        if (choice >= 0 && choice < static_cast<int>(std::size(luciaLooks::choices)))
            applyLuciaLook(ped, luciaLooks::choices[choice], option);
        break;
    case Option::SwimsuitDancer:
        applyLuciaLook(ped, luciaLooks::clubDancer, option);
        break;
    case Option::WantedLevel:
    case Option::WantedLock: {
        if (!wantedAvailable()) { report("Wanted control is unavailable"); break; }
        const int level = wantedTarget(choice);
        if (level == 0 && (menu.wantedLock || option == Option::WantedLock) && !nativeExists(policeIgnoreNative)) {
            report("Police ignore is unavailable in this build");
            break;
        }
        if (!changeWanted(ped, level, true)) { report("Wanted change was not applied"); break; }
        menu.wanted = level;
        menu.manualHeatPed = {};
        if (option == Option::WantedLock) menu.wantedLock = true;
        if (menu.wantedLock) {
            menu.lockedWanted = level;
            menu.heatPending = level == 0;
            maintainWantedLock(ped);
        } else if (level == 0) {
            menu.manualHeatPed = ped;
            clearManualHeat(ped);
        }
        report(util::fmt(tr("Wanted: %d stars"), level));
        break;
    }
    case Option::Relationship:
        if (originalRelationship < 0.f) {
            const float original = relation::current();
            if (std::isfinite(original) && original >= 0.f && original <= 100.f) originalRelationship = original;
        }
        if (!relation::setForTrainer(choice)) report("Relationship is unavailable on this build or save");
        else {
            const float actual = relation::current();
            if (std::isfinite(actual) && std::fabs(actual - choice) < 0.5f) {
                report(util::fmt(tr("Relationship set to %d/100"), choice));
            } else report("Relationship change unconfirmed; see ViceHook.log");
        }
        break;
    case Option::RemoveTracker: {
        const Vehicle car = currentVehicle(ped);
        if (!game::exists(car)) { report("Get into a vehicle first"); break; }
        vtrackers::watch(car, true, {}, true);
        report("Tracker removal requested");
        break;
    }
    case Option::RegisterCar:
    case Option::SpawnSavedCar:
    case Option::RemoveSavedCar:
        garageAction(option, choice, ped);
        break;
    case Option::Repair:
    case Option::Fuel: {
        const Vehicle car = currentVehicle(ped);
        if (!game::exists(car)) { report("Get into a vehicle first"); break; }
        if (option == Option::Repair && nativeExists(0x562E51A9867EED7Dull)) {
            VEHICLE::SET_VEHICLE_FIXED(car);
            report("Vehicle repaired");
        } else if (option == Option::Fuel && nativeExists(petrolNative)) {
            vh::invoke<void>(petrolNative, car, 1.f);
            alignas(16) float capacity[4]{}, level[4]{};
            if (nativeExists(petrolRead)) vh::invoke<void>(petrolRead, car, capacity, level);
            if (capacity[0] > 0.f && level[0] >= 0.f) {
                report(util::fmt(tr("Fuel: %.0f / %.0f"), level[0], capacity[0]));
            } else report("Fuel command sent; check the fuel gauge");
        } else report("Vehicle action unavailable");
        break;
    }
    case Option::Bag: addPocketCash(ped, wallet::kWalletCap); break;
    case Option::AddCash:
        if (choice >= 0 && choice < static_cast<int>(std::size(cashAmounts))) addPocketCash(ped, cashAmounts[choice]);
        break;
    case Option::BuckMe: {
        if (choice < 0 || choice >= static_cast<int>(std::size(checkingLimits))) break;
        int64_t before = 0, after = 0;
        const auto limit = checkingLimits[choice];
        const auto result = wallet::fillChecking(limit, &before, &after);
        if (result == wallet::Result::Ok) {
            report(util::fmt(tr("BuckMe: $%lld → $%lld"), static_cast<long long>(before), static_cast<long long>(after)));
        } else if (result == wallet::Result::AtLimit) {
            report(util::fmt(tr("BuckMe is at or above %s. No money added."), checkingLabels[choice]));
        } else if (result == wallet::Result::NoCashItem) {
            report("Deposit cash once at an ATM, then retry");
        } else if (result == wallet::Result::Unconfirmed) {
            report("BuckMe could not confirm the balance. Deposit reverted.");
        } else {
            report(util::fmt(tr("BuckMe: %s"), wallet::text(result)));
        }
        break;
    }
    default: break;
    }
}

std::string rowValue(Option option) {
    if (option == Option::SpawnSport || option == Option::SpawnBoat) {
        const int index = selectedGarageVehicle(option);
        const char* label = garageChoice(index).label;
        return std::binary_search(menu.favoriteVehicles.begin(), menu.favoriteVehicles.end(), index)
            ? std::string("* ") + label : label;
    }
    if (option == Option::SpawnFavorite || option == Option::SpawnLastGarageVehicle) {
        const int index = selectedGarageVehicle(option);
        return index < 0 ? "--" : garageChoice(index).label;
    }
    const int vehicle = vehicleGroup(option);
    if (vehicle >= 0) return vehicleGroups[vehicle].choices[menu.selectedVehicles[vehicle]].label;
    const int air = aircraftGroup(option);
    if (air >= 0) return aircraftGroups[air].models[menu.selectedAircraft[air]].label;
    const int stat = fitnessIndex(option);
    if (stat >= 0) {
        if (!menu.fitnessLoaded) return "--";
        return util::fmt(stat < 2 ? "%d%%" : "%d/4", menu.fitnessValues[stat]);
    }
    switch (option) {
    case Option::StorySources: return util::fmt(tr("Chapter %d"), menu.storyChapter + 1);
    case Option::StoryQueue: {
        const auto& saves = storySaves::entries();
        if (saves.empty()) return "--";
        return saves[menu.storySave].progress + "  " + saves[menu.storySave].slot;
    }
    case Option::AppearanceTools: return menu.appearanceTools ? "ON" : "OFF";
    case Option::Health: return menu.healthOn ? "ON" : "OFF";
    case Option::Ammo: return menu.ammoOn ? "ON" : "OFF";
    case Option::Focus: return menu.focusOn ? (menu.focusLocked ? "LOCKED" : "ON") : "OFF";
    case Option::Stamina: return menu.staminaOn ? "ON" : "OFF";
    case Option::Cash: return menu.cashOn ? "ON" : "OFF";
    case Option::AddCash: return cashLabels[menu.cashAmount];
    case Option::WearMandy: return wearlook::model() == util::modelKey(luciaLooks::mandy.model) ? "ON" : "OFF";
    case Option::WearLuciaLook: return luciaLooks::choices[menu.luciaLook].label;
    case Option::NakedMandy: return wearlook::undressed(util::modelKey("cs_mandy")) ? "ON" : "OFF";
    case Option::VehicleGod: return menu.vehicleOn ? "ON" : "OFF";
    case Option::BuckMe: return checkingLabels[menu.checkingTier];
    case Option::WantedLevel: return util::fmt(tr("%d stars"), menu.wanted);
    case Option::WantedLock: return menu.wantedLock ? "ON" : "OFF";
    case Option::Relationship: return util::fmt("%d/100", menu.relationship);
    case Option::RegisterCar: return util::fmt("%d / %d", trainerGarage::count(), trainerGarage::capacity);
    case Option::SpawnSavedCar:
    case Option::RemoveSavedCar: {
        const auto& car = trainerGarage::get(menu.garageSlot);
        return util::fmt("%d. %s", menu.garageSlot + 1, car.model ? car.setup.name.c_str() : tr("Empty slot"));
    }
    case Option::Jason: return menu.profileLoaded ? profileNames[menu.profile[0]] : "--";
    case Option::Lucia: return menu.profileLoaded ? profileNames[menu.profile[1]] : "--";
    default: return "ENTER";
    }
}

int loadHeaderArt(int resourceId, const wchar_t* name) {
    const auto resource = FindResourceW(g_module, MAKEINTRESOURCEW(resourceId), MAKEINTRESOURCEW(10));
    if (!resource) return -1;
    const auto loaded = LoadResource(g_module, resource);
    const auto* data = loaded ? LockResource(loaded) : nullptr;
    const DWORD size = SizeofResource(g_module, resource);
    if (!data || !size) return -1;

    const auto path = util::dataDir() + name;
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        const bool ok = WriteFile(file, data, size, &written, nullptr) && written == size;
        CloseHandle(file);
        if (!ok) {
            DeleteFileW(path.c_str());
            return -1;
        }
    } else {
        WIN32_FILE_ATTRIBUTE_DATA existing{};
        if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &existing) ||
            (existing.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
            existing.nFileSizeHigh || existing.nFileSizeLow != size) {
            return -1;
        }
    }
    return createTexture(util::toUtf8(path).c_str());
}

int headerArt(int page) {
    // Load each small texture at most once in a session. Plain headers work if loading fails.
    if (page == carsPage) {
        static const int garage = loadHeaderArt(103, L"f8-garage-v1.jpg");
        return garage;
    }
    if (page == profilePage || page == moneyPage) {
        static const int skyline = loadHeaderArt(104, L"f8-skyline-v1.jpg");
        return skyline;
    }
    static const int coast = loadHeaderArt(102, L"f8-coast-v1.jpg");
    return coast;
}

int weaponTexture(const weapons::CatalogWeapon& weapon) {
    static std::map<uint32_t, int> textures;
    auto [texture, first] = textures.try_emplace(weapon.hash, -1);
    if (first) {
        const auto path = util::dataDir() + util::toWide(util::fmt("weapon-images\\%08X.png", weapon.hash));
        if (util::fileExists(path)) texture->second = createTexture(util::toUtf8(path).c_str());
    }
    return texture->second;
}

const std::string& fittedMenuText(const char* localized, float width, float size) {
    using Key = std::tuple<std::string, float, float>;
    static std::map<Key, std::string> cache;
    Key key{localized, width, size};
    if (const auto found = cache.find(key); found != cache.end()) return found->second;
    if (cache.size() >= 256) cache.clear();
    return cache.emplace(std::move(key), ui::fitOverlayText(localized, width, size)).first->second;
}

extern "C" void f8Rect(float x, float y, float w, float h, uint32_t color) noexcept {
    drawRect(x, y, w, h, color);
}

extern "C" void f8Text(const char* label, float x, float y, float width, float size, uint32_t color, int32_t align) noexcept {
    const auto& text = fittedMenuText(tr(label), width, size);
    drawText(text.c_str(), x, y, size, color, align);
}

extern "C" void f8Image(int32_t texture, float x, float y, float w, float h, float opacity) noexcept {
    drawImage(texture, x, y, w, h, opacity);
}

extern "C" const char* f8WeaponName(size_t index) noexcept {
    return menu.armoryItems[index]->name.c_str();
}

void drawMenu(float scale) {
    static constexpr F8MenuHost host{f8Rect, f8Text, f8Image, f8WeaponName};
    static constexpr auto tabs = [] {
        std::array<const char*, pageCount> labels{};
        for (size_t i = 0; i < labels.size(); ++i) labels[i] = pages[i].label;
        return labels;
    }();
    constexpr size_t maxRows = std::max({std::size(playerRows), std::size(profileRows), std::size(carRows),
                                         std::size(moneyRows), std::size(outfitRows), std::size(outfitOffRows),
                                         std::size(fitnessRows), std::size(fixRows), std::size(storyRows),
                                         std::size(aircraftRows), std::size(garageRows)});
    std::array<std::string, maxRows> values;
    std::array<F8MenuRow, maxRows> rows{};
    const Page& page = visiblePage();
    const bool isArmory = menu.page == armoryPage;
    F8Armory armory{};
    if (isArmory) {
        armory.filter = weapons::categoryTitle(menu.armoryCategories[menu.armoryFilter]);
        armory.count = menu.armoryItems.size();
        armory.texture = -1;
        if (armory.count) {
            armory.selected = std::min(static_cast<size_t>(menu.armorySelected), armory.count - 1);
            const auto& weapon = *menu.armoryItems[armory.selected];
            armory.weaponCategory = weapons::categoryTitle(weapon.category);
            armory.category = weapon.category;
            armory.texture = weaponTexture(weapon);
        }
    } else {
        const auto& saves = storySaves::entries();
        for (int i = 0; i < page.count; ++i) {
            const Row& row = page.rows[i];
            const char* detail = row.detail;
            if (row.id == Option::StoryQueue && !saves.empty() && !saves[menu.storySave].title.empty())
                detail = saves[menu.storySave].title.c_str();
            else if (row.id == Option::SpawnFavorite && menu.favoriteVehicles.empty())
                detail = "Press F on a sport build or boat to save it";
            else if (row.id == Option::SpawnLastGarageVehicle && menu.lastGarageVehicle < 0)
                detail = "Spawn a sport build or boat to use this";
            if (menu.usingController && canFavorite(row.id)) {
                if (row.id == Option::SpawnBoat) detail = u8"Open water · hold A / × to favorite";
                else if (row.id != Option::SpawnFavorite) detail = u8"Hold A / × to favorite";
                else if (!menu.favoriteVehicles.empty()) detail = u8"Hold A / × to remove";
                else detail = u8"Hold A / × on a sport build or boat";
            }
            auto& value = values[i];
            value = rowValue(row.id);
            const bool adjustable = row.id == Option::WantedLock ||
                (value != "ON" && value != "OFF" && value != "LOCKED" && value != "ENTER" &&
                 value != "--" && row.id != Option::RegisterCar && row.id != Option::SpawnLastGarageVehicle &&
                 (row.id != Option::SpawnFavorite || menu.favoriteVehicles.size() > 1));
            rows[i] = {row.title, detail, value.c_str(), static_cast<uint8_t>(adjustable)};
        }
    }
    const auto now = GetTickCount64();
    const auto progress = [now](ULONGLONG began, ULONGLONG duration) {
        return menu.animate ? static_cast<float>(std::min(now - began, duration)) / static_cast<float>(duration) : 1.f;
    };
    const char* status = !menu.supported ? "Waiting for a supported game session" :
                         menu.busy ? "Working..." :
                         now < menu.statusUntil ? menu.status.c_str() : nullptr;
    const F8MenuFrame frame{
        tabs.data(), tabs.size(), rows.data(), static_cast<size_t>(page.count), isArmory ? &armory : nullptr,
        menu.subpage ? page.label : nullptr, status, menuKeyLabel(), static_cast<size_t>(menu.page),
        static_cast<size_t>(menu.selected), scale, progress(menu.openedAt, 150), progress(menu.pageChangedAt, 170),
        headerArt(menu.page), static_cast<uint8_t>(menu.persian), static_cast<uint8_t>(menu.supported),
        static_cast<uint8_t>(menu.usingController)
    };
    vice_f8_draw(&frame, &host);
}

void updateReadiness(ULONGLONG& nextCheck) {
    const ULONGLONG now = GetTickCount64();
    if (menu.supported || now < nextCheck) return;
    nextCheck = now + 1000;
    if (getGameVersion() != KEROSENE_GAME_BUILD || !checkNatives()) return;
    menu.supported = true;
    util::log("Vodka Trainer: game natives ready");
}

void interfaceScript() {
    ULONGLONG nextCheck = 0, nextAbility = 0, nextWanted = 0, nextArmoryCheck = 0;
    util::Ini prefs;
    prefs.load(util::dataDir() + L"language.ini");
    menu.persian = prefs.geti("persian", 0) != 0;
    util::Ini controllerPrefs;
    controllerPrefs.load(util::dataDir() + L"trainer_controller.ini");
    const auto openGesture = util::lower(util::trim(controllerPrefs.get("open_button", "r3")));
    const WORD openButton = openGesture == "off" ? 0 : openGesture == "l3"
        ? XINPUT_GAMEPAD_LEFT_THUMB : XINPUT_GAMEPAD_RIGHT_THUMB;
    loadFavorites();
    BOOL animationsEnabled = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animationsEnabled, 0)) {
        menu.animate = animationsEnabled != FALSE;
    }
    models::load();
    util::log("Vice City Trainer 0.10.28: started. Press %s. Game build stamp: %u", menuKeyLabel(), getGameVersion());
    const auto welcome = openButton
        ? util::fmt(tr("Vice City Trainer 0.10.28 · %s / Hold %s"), menuKeyLabel(),
            openButton == XINPUT_GAMEPAD_LEFT_THUMB ? "L3" : "R3")
        : util::fmt("Vice City Trainer 0.10.28 · %s", menuKeyLabel());
    showNotification(welcome.c_str());
    for (;;) {
        updateReadiness(nextCheck);
        const bool keepCloseFromGame = pollController(openButton);
        if (menu.open) blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
        else if (keepCloseFromGame) blockGameInput(VH_BLOCK_PAD_NAV);
        if (menu.supported) {
            vtrackers::tick(util::now());
            relation::tick(util::now());
            if (!menu.busy) {
                const auto time = GetTickCount64();
                if ((menu.wantedLock || menu.manualHeatPed.valid()) && time >= nextWanted) {
                    nextWanted = time + 750;
                    const auto ped = game::me();
                    if (menu.wantedLock) maintainWantedLock(ped);
                    else clearManualHeat(ped);
                }
            }
            if (menu.open && menu.page == 5) {
                const auto character = activeStoryCharacter();
                if (menu.fitnessCharacter != character) menu.fitnessLoaded = false;
                int slot = 0;
                if (!menu.fitnessLoaded && canPlay(game::me()) && fitnessReady(character, slot)) {
                    readFitness(slot, character);
                    menu.fitnessCharacter = character;
                    menu.fitnessLoaded = true;
                }
            }
            const bool showProfiles = menu.open && menu.page == 1 && !menu.profileLoaded;
            if (showProfiles || menu.healthOn || menu.ammoOn || protectedPed.valid() || ammoPed.valid() ||
                menu.focusOn || menu.staminaOn || menu.vehicleOn || protectedVehicle.valid()) {
                const Ped ped = game::me();
                const Ped current = canPlay(ped) ? ped : Ped{};
                applyHealth(current);
                applyAmmo(current);
                if (menu.vehicleOn || protectedVehicle.valid()) protectVehicle(currentVehicle(current));
                if (current.valid()) {
                    if (showProfiles && profileAvailable()) {
                        menu.profile[0] = readProfile(0);
                        menu.profile[1] = readProfile(1);
                        if (!menu.wantedLock && wantedAvailable()) menu.wanted = std::clamp(PLAYER::GET_PLAYER_WANTED_LEVEL(current), 0, 5);
                        const float points = relation::current();
                        if (std::isfinite(points) && points >= 0 && points <= 100) menu.relationship = static_cast<int>(std::lround(points));
                        menu.profileLoaded = true;
                    }
                    const auto now = GetTickCount64();
                    if ((menu.focusOn || menu.staminaOn) && now >= nextAbility) {
                        nextAbility = now + 250;
                        refreshAbilities(current);
                    }
                }
            }
        }
        if (menu.open) {
            const auto time = GetTickCount64();
            if (menu.page == armoryPage && menu.supported && !menu.catalog && time >= nextArmoryCheck) {
                nextArmoryCheck = time + 500;
                const auto& entries = weapons::catalog();
                if (!entries.empty()) {
                    menu.catalog = &entries;
                    for (const auto& entry : entries) {
                        if (std::find(menu.armoryCategories.begin(), menu.armoryCategories.end(), entry.category) == menu.armoryCategories.end())
                            menu.armoryCategories.push_back(entry.category);
                    }
                    std::sort(menu.armoryCategories.begin(), menu.armoryCategories.end());
                    filterArmory();
                }
            }
            drawMenu(menuHorizontalScale());
        }
        WAIT(0);
    }
}

void workerScript() {
    ULONGLONG nextStoryPoll = 0;
    ULONGLONG recoveryCheck = 0, fixReadySince = 0;
    Ped recoveryPed;
    for (;;) {
        WAIT(0);
        if (!menu.supported) continue;
        const auto started = GetTickCount64();
        if (started >= nextStoryPoll) {
            nextStoryPoll = started + 75;
            if (const char* status = storySaves::poll()) {
                if (std::string_view(status) == "Choose a save and press Enter") {
                    menu.storySave = 0;
                    if (menu.subpage == &storyPage) menu.selected = 1;
                }
                report(status);
            }
        }
        if (menu.pending != Option::None) {
            const Option option = menu.pending;
            const int choice = menu.pendingValue;
            menu.pending = Option::None;
            menu.busy = true;
            perform(option, choice, game::me());
            menu.busy = false;
        }
        const auto now = GetTickCount64();
        if (menu.repairPending != Option::None && now >= recoveryCheck) {
            recoveryCheck = now + 250;
            const Ped ped = game::me();
            if (!readyForFixGame(ped) || recoveryPed != ped) {
                recoveryPed = ped;
                fixReadySince = now;
            } else if (now >= fixReadySince + 1250) {
                const auto repair = menu.repairPending;
                menu.repairPending = Option::None;
                recoveryPed = {};
                menu.busy = true;
                finishFixGame(ped, repair);
                menu.busy = false;
            }
        }
        refillUnlimitedCash(now);
    }
}

} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        scriptRegister(module, interfaceScript);
        scriptRegister(module, workerScript);
        scriptRegister(module, jobs::workerMain);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
