#include "solution.hpp"
#include "../cli.hpp"

void print(const std::string& label, const BestCut& selected) {
    auto f = selected.result();
    std::cout << label;
    if (!f) {
        std::cout << " | no fragment\n";
        return;
    }
    std::cout << " | " << f->first << '-' << f->last << " | clips = "
              << f->length() << " | time = " << f->seconds << " s\n";
}

void solve(Input& in) {
    int n = in.number(0, 100000);
    int m = in.number(0, 100000);
    std::vector<std::string> request;
    std::vector<Shot> recording;
    for (int i = 0; i < m; ++i) request.push_back(in.word());
    for (int i = 0; i < n; ++i) recording.push_back({in.word(), in.number(0, 86400)});
    in.finish();

    Timeline timeline(recording);
    BestCut shortest(BestCut::Criterion::Clips);
    BestCut quickest(BestCut::Criterion::Seconds);
    RangeCounter count;
    timeline.scan(request, {shortest, quickest, count});
    print("Fewest clips", shortest);
    print("Least time", quickest);
    std::cout << "Valid ranges = " << count.result() << '\n';
}

int main(int argc, char** argv) {
    const char* example = R"(9 3
stage stage crowd
stage 6
crowd 8
stage 5
CUT 0
stage 2
light 1
crowd 2
stage 2
banner 3)";
    return runExample(argc, argv, example, solve);
}
