#include "kerosene.h"

#include <array>

namespace trainerGarage {
namespace {
std::array<SavedCar, capacity> cars;
std::array<Vehicle, capacity> liveCars;
bool loaded = false;

std::wstring path() { return util::dataDir() + L"trainer_garage.ini"; }
std::string key(int slot, const char* field) { return util::fmt("slot%d_%s", slot + 1, field); }

bool persist() {
    util::Ini ini;
    for (int i = 0; i < capacity; ++i) {
        const auto& car = cars[i];
        if (!car.model) continue;
        ini.set(key(i, "model"), util::fmt("%016llX", (unsigned long long)car.model));
        ini.set(key(i, "setup"), vpresets::encode(car.setup));
        for (size_t j = 0; j < car.paint.size(); ++j)
            ini.set(key(i, util::fmt("paint%zu", j).c_str()), util::fmt("%08X", car.paint[j]));
    }
    return ini.save(path(), "# Vice City Trainer garage\n");
}
}

void load() {
    if (loaded) return;
    loaded = true;
    util::Ini ini;
    ini.load(path());
    for (int i = 0; i < capacity; ++i) {
        auto& car = cars[i];
        const auto model = ini.get(key(i, "model"));
        if (model.size() != 16 || model.find_first_not_of("0123456789ABCDEFabcdef") != std::string::npos) continue;
        car.model = strtoull(model.c_str(), nullptr, 16);
        car.setup = vpresets::decode(ini.get(key(i, "setup")));
        if (car.setup.items.size() > 128) car.setup.items.clear();
        if (car.setup.presets.size() > 32) car.setup.presets.clear();
        for (int j = 0; j < 4; ++j) {
            const auto paint = ini.get(key(i, util::fmt("paint%d", j).c_str()));
            car.paint.push_back(paint.size() == 8 ? uint32_t(strtoul(paint.c_str(), nullptr, 16)) : 0u);
        }
    }
}

int count() {
    load();
    return int(std::count_if(cars.begin(), cars.end(), [](const SavedCar& car) { return car.model != 0; }));
}

const SavedCar& get(int slot) {
    load();
    static const SavedCar empty;
    return slot >= 0 && slot < capacity ? cars[slot] : empty;
}

Result save(const Vehicle& v, uint32_t knownPreset, int* slot) {
    load();
    if (!game::exists(v)) return Result::Unavailable;
    int empty = -1;
    for (int i = 0; i < capacity; ++i) {
        if (cars[i].model && liveCars[i] == v) {
            if (slot) *slot = i;
            return Result::AlreadySaved;
        }
        if (!cars[i].model && empty < 0) empty = i;
    }
    if (empty < 0) return Result::Full;
    SavedCar car;
    car.model = game::modelOf(v);
    if (!car.model) return Result::Unavailable;
    const auto* model = models::find(models::VEHICLES, car.model);
    car.setup.name = model ? models::prettyName(model->name) : util::fmt("0x%016llX", (unsigned long long)car.model);
    car.setup.preset = knownPreset;
    car.setup.presets = vpresets::possible(v);
    if (car.setup.presets.size() > 32) car.setup.presets.resize(32);
    car.setup.items = vpresets::items(v);
    if (car.setup.items.size() > 128) car.setup.items.clear();
    car.paint = vcustom::capturePaint(v);
    cars[empty] = std::move(car);
    if (!persist()) {
        cars[empty] = {};
        return Result::WriteFailed;
    }
    liveCars[empty] = v;
    if (slot) *slot = empty;
    return Result::Saved;
}

Result remove(int slot) {
    if (!get(slot).model) return Result::Empty;
    SavedCar previous = std::move(cars[slot]);
    cars[slot] = {};
    if (!persist()) {
        cars[slot] = std::move(previous);
        return Result::WriteFailed;
    }
    liveCars[slot] = {};
    return Result::Saved;
}
}  // namespace trainerGarage
