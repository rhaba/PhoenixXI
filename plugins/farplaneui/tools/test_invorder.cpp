// Headless test for src/invorder.hpp (the Items window's bag order).
#include "invorder.hpp"

#include <cstdio>
#include <string>

using namespace farplaneui::invorder;

namespace
{
    int failures = 0, checks = 0;
    void Check(bool ok, const std::string& what)
    {
        ++checks;
        if (!ok)
        {
            ++failures;
            std::printf("FAIL: %s\n", what.c_str());
        }
    }
    auto Ids(const std::vector<uint8_t>& view, const std::vector<Slot>& now) -> std::vector<uint16_t>
    {
        std::vector<uint16_t> ids;
        for (const uint8_t i : view)
            for (const Slot& s : now)
                if (s.index == i)
                    ids.push_back(s.id);
        return ids;
    }
}

int main(void)
{
    // Slot order: an Echo Drops (4151), a Fire Crystal (4096), a Hi-Potion (4116), Fire Crystals again.
    std::vector<Slot> bag = {{1, 4151, 3}, {2, 4096, 5}, {3, 4116, 1}, {4, 4096, 12}};
    Order o;
    auto v = o.View(bag);
    Check(Ids(v, bag) == std::vector<uint16_t>{4096, 4096, 4116, 4151}, "first view is sorted by item id");
    Check(v.size() == 4 && v[0] == 4 && v[1] == 2, "the same item: fuller stack first");

    // A new item arrives in a free slot: it goes to the end, the rest keep their places.
    bag.push_back({5, 4112, 1}); // Potion: sorts before Hi-Potion, but shows last until a sort
    v = o.View(bag);
    Check(Ids(v, bag) == std::vector<uint16_t>{4096, 4096, 4116, 4151, 4112}, "new item goes last");

    // An item leaves: the rest close up, still in place.
    bag.erase(bag.begin() + 2); // the Hi-Potion in slot 3
    v = o.View(bag);
    Check(Ids(v, bag) == std::vector<uint16_t>{4096, 4096, 4151, 4112}, "a gone item drops out");

    // A slot that now holds a different item counts as new.
    bag[0].id = 4300;
    v = o.View(bag);
    Check(Ids(v, bag) == std::vector<uint16_t>{4096, 4096, 4112, 4300}, "a changed slot goes last: " + std::to_string(v.size()));

    // Sort: everything in item id order again.
    o.Resort();
    v = o.View(bag);
    Check(Ids(v, bag) == std::vector<uint16_t>{4096, 4096, 4112, 4300}, "resort");

    // Stacks merged by the server's sort: the emptied slot drops out, the merged one keeps its place.
    bag = {{2, 4096, 17}, {5, 4112, 1}, {1, 4300, 1}};
    v = o.View(bag);
    Check(Ids(v, bag) == std::vector<uint16_t>{4096, 4112, 4300} && v[0] == 2, "merge keeps the order");

    Check(Order{}.View({}).empty(), "an empty bag");

    // The game's list of 2026-12-07, with the items' own sort numbers: crystals first, then the Nest Chest Key (1040).
    std::vector<Slot> game = {{1, 4428, 2, 200}, {2, 1040, 1, 100}, {3, 4101, 6, 0}, {4, 4370, 4, 200}, {5, 4096, 4, 0},
        {6, 4181, 1, 200}, {7, 4097, 1, 0}, {8, 4374, 8, 200}, {9, 4099, 9, 0}, {10, 4373, 3, 200}};
    Order g;
    v = g.View(game);
    Check(Ids(v, game) == std::vector<uint16_t>{4096, 4097, 4099, 4101, 1040, 4181, 4370, 4373, 4374, 4428}, "the game's order");

    // Materials have low ids and go last; weapons are together by kind, then armor by slot (sort numbers from the item DATs).
    std::vector<Slot> mixed = {{1, 640, 12, 65000}, {2, 13446, 1, 51076}, {3, 17320, 99, 11586}, {4, 4116, 1, 200}, {5, 12289, 1, 50099},
        {6, 16449, 1, 10191}, {7, 4104, 1, 1}, {8, 4096, 5, 0}};
    Order m;
    v = m.View(mixed);
    Check(Ids(v, mixed) == std::vector<uint16_t>{4096, 4104, 4116, 16449, 17320, 12289, 13446, 640}, "materials after gear and food");

    std::printf("invorder: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
