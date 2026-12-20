#include "solution.hpp"
#include "../test.hpp"

bool matches(const std::optional<Kit>& kit, const std::string& names,
             int weight, int fee, int score) {
    if (!kit) return false;
    std::string ids;
    int w = 0, f = 0, s = 0;
    for (const auto& item : kit->items) {
        ids += item.id;
        w += item.weight;
        f += item.fee;
        s += item.score;
    }
    return ids == names && w == weight && f == fee && s == score
        && w == kit->weight && f == kit->fee && s == kit->score;
}

// Полный перебор по категориям для сверки с динамическим программированием.
int enumerate(const std::vector<Category>& groups, std::size_t i, int w, int b) {
    if (w < 0 || b < 0) return -1;
    if (i == groups.size()) return 0;
    int best = groups[i].required ? -1 : enumerate(groups, i + 1, w, b);
    for (const auto& item : groups[i].options) {
        int value = enumerate(groups, i + 1, w - item.weight, b - item.fee);
        if (value >= 0) best = std::max(best, value + item.score);
    }
    return best;
}

bool compareWithEnumeration() {
    for (int flags = 0; flags < 8; ++flags) {
        std::vector<Category> groups = {
            {"Lens", (flags & 1) != 0, {{"A",2,3,6}, {"B",4,5,10}}},
            {"Stand",(flags & 2) != 0, {{"C",3,2,7}, {"D",2,4,8}}},
            {"Sound",(flags & 4) != 0, {{"E",1,0,3}, {"F",1,3,6}}}
        };
        KitPlanner solver(groups);
        for (int w = 0; w <= 7; ++w) {
            for (int b = 0; b <= 9; ++b) {
                auto kit = solver.choose(w, b);
                int expected = enumerate(groups, 0, w, b);
                if ((kit ? kit->score : -1) != expected) return false;
                if (!kit) continue;
                if (kit->weight > w || kit->fee > b) return false;
                for (const auto& group : groups) {
                    int used = 0;
                    for (const auto& item : kit->items)
                        for (const auto& g : group.options)
                            if (g.id == item.id) ++used;
                    if (used > 1 || (group.required && used != 1)) return false;
                }
            }
        }
    }
    return true;
}

int main() {
    Tests t;
    KitPlanner demo({
        {"Optics",true,{{"Standard",2,3,6},{"Zoom",4,5,10}}},
        {"Stabilizer",false,{{"Tripod",3,2,7},{"Gimbal",2,4,8}}},
        {"Sound",true,{{"Mic",1,1,3},{"Radio",1,3,6}}},
        {"Light",false,{{"LED",1,2,5}}}
    });
    t.check(matches(demo.choose(7,9), "StandardTripodMicLED",7,8,21), "K1 best kit");
    t.check(!demo.choose(2,9), "K2 insufficient capacity");
    t.check(!demo.choose(7,3), "K3 insufficient funds");
    t.check(matches(demo.choose(3,4),"StandardMic",3,4,9), "K4 exact limits");
    t.check(matches(KitPlanner({}).choose(0,0),"",0,0,0), "K5 empty catalog");
    t.check(!KitPlanner({{"X",true,{}}}).choose(5,5), "K6 empty required group");
    KitPlanner single({{"X",false,{{"A",1,1,4},{"B",1,1,5}}}});
    t.check(matches(single.choose(5,5),"B",1,1,5), "K7 alternatives cannot be combined");
    t.check(matches(KitPlanner({{"X",true,{{"A",1,0,0}}}}).choose(1,0),"A",1,0,0),
            "K8 zero score is feasible");
    t.check(matches(KitPlanner({{"X",true,{{"A",3,1,5},{"B",1,1,5}}}}).choose(3,1),
                    "A",3,1,5), "K9 first alternative wins tie");
    t.invalid([] { KitPlanner({{"X",true,{{"A",0,1,1}}}}); }, "K10 invalid weight");
    t.invalid([] { KitPlanner({{"X",true,{{"A",1,1,1},{"A",2,3,4}}}}); }, "K11 repeated ID");
    t.invalid([&] { demo.choose(1,-1); }, "K12 negative budget");
    t.check(compareWithEnumeration(), "K13 compare with enumeration on 640 cases");
    return t.finish();
}
