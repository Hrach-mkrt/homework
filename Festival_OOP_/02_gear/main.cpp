#include "solution.hpp"
#include "../cli.hpp"

void solve(Input& in) {
    int n = in.number(0, 16);
    int capacity = in.number(0, 50);
    int budget = in.number(0, 200);
    std::vector<Category> groups;
    for (int i = 0; i < n; ++i) {
        Category group{in.word(), in.number(0, 1) == 1, {}};
        int count = in.number(0, 10);
        for (int j = 0; j < count; ++j)
            group.options.push_back({in.word(), in.number(1, 1000),
                                     in.number(0, 10000), in.number(0, 10000)});
        groups.push_back(group);
    }
    in.finish();
    KitPlanner planner(groups);
    auto kit = planner.choose(capacity, budget);
    if (!kit) {
        std::cout << "No feasible kit\n";
        return;
    }
    std::cout << "Kit:";
    for (const auto& g : kit->items) std::cout << ' ' << g.id;
    std::cout << "\nWeight = " << kit->weight << " / " << capacity << " kg\n";
    std::cout << "Fee = " << kit->fee << " / " << budget << "\n";
    std::cout << "Score = " << kit->score << '\n';
}

int main(int argc, char** argv) {
    const char* example = R"(4 7 9
Optics 1 2
Standard 2 3 6
Zoom 4 5 10
Stabilizer 0 2
Tripod 3 2 7
Gimbal 2 4 8
Sound 1 2
Mic 1 1 3
Radio 1 3 6
Light 0 1
LED 1 2 5)";
    return runExample(argc, argv, example, solve);
}
