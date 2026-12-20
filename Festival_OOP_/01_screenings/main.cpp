#include "solution.hpp"
#include "../cli.hpp"

void print(const std::string& title, const Plan& plan) {
    std::cout << title << " |";
    for (const auto& f : plan.films) std::cout << ' ' << f.id;
    std::cout << " | films = " << plan.films.size() << " | score = " << plan.score << '\n';
}

void solve(Input& in) {
    int n = in.number(0, 10000);
    int gap = in.number(0, 1440);
    std::vector<Screening> films;
    for (int i = 0; i < n; ++i) {
        films.push_back({in.word(), in.number(0, 1440), in.number(0, 1440),
                         in.number(1, 10000)});
    }
    in.finish();
    Schedule schedule(films, gap);
    print("Most films", schedule.makePlan(MostFilms{}));
    print("Best score", schedule.makePlan(BestScore{}));
}

int main(int argc, char** argv) {
    const char* example = R"(5 5
A 600 720 10
B 600 635 3
C 640 680 4
D 670 730 5
E 725 760 4)";
    return runExample(argc, argv, example, solve);
}
