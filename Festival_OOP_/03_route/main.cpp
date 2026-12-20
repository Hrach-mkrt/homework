#include "solution.hpp"
#include "../cli.hpp"

void print(const std::string& label, const std::optional<Route>& route) {
    std::cout << label;
    if (!route) {
        std::cout << " | no route\n";
        return;
    }
    std::cout << " | steps = " << route->steps() << " | time = " << route->seconds << " s\n";
    for (Cell p : route->path)
        std::cout << '(' << p.row << ',' << p.col << ')';
    std::cout << '\n';
}

void solve(Input& in) {
    int rows = in.number(1, 200);
    int cols = in.number(1, 200);
    std::vector<std::string> map;
    for (int i = 0; i < rows; ++i) {
        std::string row = in.word();
        if (static_cast<int>(row.size()) != cols)
            throw std::invalid_argument("Wrong row length");
        map.push_back(row);
    }
    Cell start{in.number(0,rows-1), in.number(0,cols-1)};
    Cell goal{in.number(0,rows-1), in.number(0,cols-1)};
    in.finish();

    Navigator navigator{Hall(map)};
    print("Fewest steps", navigator.find(start, goal, FewestSteps{}));
    print("Fastest", navigator.find(start, goal, Fastest{}));
}

int main(int argc, char** argv) {
    const char* example = R"(5 7
K######
.######
..D~~~.
##.###.
##.....
2 0 2 6)";
    return runExample(argc, argv, example, solve);
}
