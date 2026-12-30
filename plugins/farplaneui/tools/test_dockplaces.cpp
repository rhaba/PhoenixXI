// Tests for src/usability/dock_places.hpp (which saved places belong to which dock layout).
#include "usability/dock_places.hpp"

#include <cstdio>
#include <string>

namespace
{
    using namespace farplaneui::ember;
    using namespace farplaneui::ember::usab::dockplaces;

    int failures = 0;
    void Check(bool ok, const std::string& what)
    {
        if (!ok)
        {
            std::fprintf(stderr, "FAIL: %s\n", what.c_str());
            ++failures;
        }
    }

    void Put(Kv& kv, const std::string& id, int x, int y, int w, int h)
    {
        kv["layout." + id + ".x"] = std::to_string(x);
        kv["layout." + id + ".y"] = std::to_string(y);
        kv["layout." + id + ".w"] = std::to_string(w);
        kv["layout." + id + ".h"] = std::to_string(h);
    }
    auto Has(const Kv& kv, const std::string& id) -> bool { return kv.count("layout." + id + ".x") != 0; }
    auto Same(const Kv& a, const Kv& b, const std::string& id) -> bool
    {
        for (const char* key : {"x", "y", "w", "h"})
        {
            const std::string k = "layout." + id + "." + key;
            if (a.count(k) == 0 || b.count(k) == 0 || a.at(k) != b.at(k))
                return false;
        }
        return true;
    }

    // Modern's stock places with one party member.
    const std::vector<Stock> kStock = {{"chat", 889, 1059}, {"minimap", 889, 1059}, {"dock_dmg", 889, 1059}, {"party", 1019, 1053}, {"gear", 889, 1059}};
    const char* const kDock[]       = {"chat", "minimap", "dock_dmg", "party", "gear"};
    const char* const kFree[]       = {"target", "castbar", "alerts"};

    // A 3.34 file written in Modern with a full party: nothing in the dock dragged, the three free panels moved.
    auto OldModern() -> Kv
    {
        Kv kv;
        Put(kv, "chat", 20, 889, 683, 170);
        Put(kv, "minimap", 718, 889, 170, 170);
        Put(kv, "dock_dmg", 898, 889, 300, 170);
        Put(kv, "party", 1540, 849, 360, 204);
        Put(kv, "gear", 1210, 889, 164, 170);
        Put(kv, "target", 100, 200, 575, 46);
        Put(kv, "castbar", 300, 400, 320, 40);
        Put(kv, "alerts", 700, 150, 520, 48);
        return kv;
    }
} // namespace

int main()
{
    // 3.34 file, Ember in use: Ember keeps every place as it is.
    {
        Kv old = OldModern();
        Put(old, "gear", 40, 600, 164, 170);
        Check(PlacesFor(old, DockLayout::Ember, DockLayout::Ember, kStock, false) == old, "Ember keeps an old file's places untouched");
        const Kv modern = PlacesFor(old, DockLayout::Modern, DockLayout::Ember, kStock, false);
        for (const char* id : kDock)
            Check(!Has(modern, id), std::string("Modern ignored the old place of ") + id + ", and still does");
        for (const char* id : kFree)
            Check(Same(modern, old, id), std::string("Modern keeps the old place of ") + id);
    }

    // 3.34 file, Modern in use: Modern's own places for the dock panels do not become Ember's.
    {
        Kv old = OldModern();
        const Kv ember = PlacesFor(old, DockLayout::Ember, DockLayout::Modern, kStock, false);
        for (const char* id : kDock)
            Check(!Has(ember, id), std::string("Ember does not take Modern's place for ") + id);
        for (const char* id : kFree)
            Check(Same(ember, old, id), std::string("Ember keeps the old place of ") + id);
        const Kv modern = PlacesFor(old, DockLayout::Modern, DockLayout::Modern, kStock, false);
        for (const char* id : kDock)
            Check(!Has(modern, id), std::string("an old place of ") + id + " does not start working in Modern");

        // Dragged in Ember before the player went to Modern: Ember gets them back.
        Put(old, "chat", 20, 700, 683, 359); // made taller, so only its bottom is the stock one
        Put(old, "party", 1100, 300, 623, 169);
        const Kv dragged = PlacesFor(old, DockLayout::Ember, DockLayout::Modern, kStock, false);
        Check(Same(dragged, old, "chat"), "Ember keeps a chat the player made taller");
        Check(Same(dragged, old, "party"), "Ember keeps a party the player moved");
        Check(!Has(dragged, "gear"), "and still not Modern's place for the gear");
    }

    // A file that went to Modern with the party's Ember place still in it (seen in a real one): nothing was dragged, so nothing
    // may be pinned in Ember, where the party's place follows its status icons.
    {
        const std::vector<Stock> stock = {{"chat", 857, 1058}, {"minimap", 857, 1058}, {"dock_dmg", 857, 1058}, {"party", 1026, 1060}, {"gear", 857, 1058}};
        Kv old;
        Put(old, "chat", 22, 857, 653, 201);
        Put(old, "minimap", 691, 857, 201, 201);
        Put(old, "dock_dmg", 908, 857, 200, 201);
        Put(old, "party", 1292, 857, 410, 201);
        Put(old, "gear", 1718, 857, 180, 201);
        Check(PlacesFor(old, DockLayout::Ember, DockLayout::Modern, stock, false).empty(), "Ember's stock places in a Modern file pin nothing");
    }

    // 3.34 file, Ember in use at a UI scale: the dock has another size now, so a stock place must not pin a panel.
    {
        Kv old = OldModern();
        Put(old, "party", 1114, 889, 623, 170);
        Put(old, "gear", 40, 600, 164, 170);
        const Kv ember = PlacesFor(old, DockLayout::Ember, DockLayout::Ember, kStock, true);
        for (const char* id : {"chat", "minimap", "dock_dmg", "party"})
            Check(!Has(ember, id), std::string("at a UI scale, the old stock place of ") + id + " is dropped");
        Check(Same(ember, old, "gear"), "and a panel the player moved stays");
        for (const char* id : kFree)
            Check(Same(ember, old, id), std::string("as does ") + id);
    }

    // The rest of a session file stays out of the places, or one layout's set would carry a copy of the display settings.
    {
        Kv old             = OldModern();
        old["layout.active"] = "solo";
        old["display.uiScale"] = "1.25";
        old["rail.left"]       = "loot";
        Check(PlacesFor(old, DockLayout::Ember, DockLayout::Ember, kStock, false) == OldModern(), "only panel places are taken from a file");
    }

    // A new character's empty file gives every layout its stock places.
    Check(PlacesFor(Kv{}, DockLayout::Ember, DockLayout::Modern, kStock, false).empty(), "no file: nothing for Ember");
    Check(PlacesFor(Kv{}, DockLayout::Modern, DockLayout::Modern, kStock, false).empty(), "no file: nothing for Modern");

    // A new file gives each layout back its own set, whichever is in use when it is read.
    {
        Kv ember, modern;
        Put(ember, "chat", 1, 2, 300, 100);
        Put(modern, "chat", 5, 6, 400, 200);
        Kv file       = modern;
        file[kDockKey] = DockLayoutName(DockLayout::Modern);
        AddSet(file, DockLayout::Ember, ember);
        Check(HasSet(file, DockLayout::Ember) && !HasSet(file, DockLayout::Modern), "only the layout not in use has a prefixed set");
        for (const DockLayout current : {DockLayout::Ember, DockLayout::Modern})
        {
            Check(PlacesFor(file, DockLayout::Ember, current, kStock, false) == ember, "Ember's set comes back as it was");
            Check(PlacesFor(file, DockLayout::Modern, current, kStock, false) == modern, "Modern's set comes back as it was");
        }
        // A layout this version does not know: its places are nobody else's.
        file[kDockKey] = "later";
        Check(PlacesFor(file, DockLayout::Modern, DockLayout::Modern, kStock, false).empty(), "an unknown layout's places are not taken");
        Check(PlacesFor(file, DockLayout::Ember, DockLayout::Modern, kStock, false) == ember, "and the known set is still read");
    }

    if (failures == 0)
        std::printf("dock places: ok\n");
    return failures == 0 ? 0 : 1;
}
