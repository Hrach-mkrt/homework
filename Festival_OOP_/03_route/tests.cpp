#include "solution.hpp"
#include "../test.hpp"
#include <cstdlib>

bool valid(const std::vector<std::string>& map, const Route& r, Cell a, Cell b) {
    if (r.path.empty() || !(r.path.front() == a) || !(r.path.back() == b)) return false;
    bool pass = false;
    int seconds = 0;
    for (std::size_t i = 0; i < r.path.size(); ++i) {
        Cell p = r.path[i];
        if (p.row < 0 || p.row >= static_cast<int>(map.size()) ||
            p.col < 0 || p.col >= static_cast<int>(map[0].size())) return false;
        char ch = map[p.row][p.col];
        if (ch == '#' || (ch == 'D' && !pass)) return false;
        if (ch == 'K') pass = true;
        if (i > 0) {
            Cell prev = r.path[i - 1];
            if (std::abs(p.row - prev.row) + std::abs(p.col - prev.col) != 1) return false;
            seconds += ch == '~' ? 4 : 1;
        }
    }
    return seconds == r.seconds;
}

// Эталон для карт 2 x 3. Последовательно улучшаем расстояния по всем рёбрам
// (Беллман — Форд), без приоритетной очереди и без кода класса Navigator.
int reference(const std::string& tiles, bool timed) {
    const int inf = 10000;
    std::vector<int> d(12, inf);
    d[0] = 0;
    for (int i = 0; i < 11; ++i) {
        for (int s = 0; s < 12; ++s) {
            int from = s % 6;
            for (int to = 0; to < 6; ++to) {
                int step = std::abs(from/3 - to/3) + std::abs(from%3 - to%3);
                if (step != 1 || tiles[to] == '#' || (tiles[to] == 'D' && s < 6)) continue;
                int id = to + ((s >= 6 || tiles[to] == 'K') ? 6 : 0);
                d[id] = std::min(d[id], d[s] + (timed && tiles[to] == '~' ? 4 : 1));
            }
        }
    }
    int answer = std::min(d[5], d[11]);
    return answer == inf ? -1 : answer;
}

bool allSmallMaps() {
    for (int code = 0; code < 625; ++code) {
        std::string tiles(6, '.');
        int number = code;
        for (int p = 1; p <= 4; ++p) {
            tiles[p] = ".#~KD"[number % 5];
            number /= 5;
        }
        std::vector<std::string> map{tiles.substr(0,3),tiles.substr(3)};
        Navigator nav{Hall(map)};
        auto a = nav.find({0,0},{1,2},FewestSteps{});
        auto b = nav.find({0,0},{1,2},Fastest{});
        if ((a ? a->steps() : -1) != reference(tiles, false)) return false;
        if ((b ? b->seconds : -1) != reference(tiles, true)) return false;
        if (a && !valid(map,*a,{0,0},{1,2})) return false;
        if (b && !valid(map,*b,{0,0},{1,2})) return false;
    }
    return true;
}

int main() {
    Tests t;
    std::vector<std::string> map{"K######",".######","..D~~~.","##.###.","##....."};
    Navigator nav{Hall(map)};
    Cell a{2,0}, b{2,6};
    auto shortWay = nav.find(a,b,FewestSteps{});
    auto quickWay = nav.find(a,b,Fastest{});
    t.check(shortWay && shortWay->steps() == 10 && shortWay->seconds == 19 &&
            valid(map,*shortWay,a,b), "R1 shortest route");
    t.check(quickWay && quickWay->steps() == 14 && quickWay->seconds == 14 &&
            valid(map,*quickWay,a,b), "R2 fastest route");
    t.check(shortWay && shortWay->path.size() > 4 && shortWay->path[4] == a,
            "R3 same cell after getting pass");
    auto zero = nav.find(a,a,Fastest{});
    t.check(zero && zero->steps() == 0 && zero->seconds == 0, "R4 same point");
    t.check(!nav.find(a,{0,3},Fastest{}), "R5 wall at goal");
    t.check(!Navigator(Hall({".D."})).find({0,0},{0,2},Fastest{}), "R6 no pass");
    auto doors = Navigator(Hall({"KDD"})).find({0,0},{0,2},Fastest{});
    t.check(doors && doors->seconds == 2, "R7 reusable pass on start");
    t.check(!Navigator(Hall({".#","#."})).find({0,0},{1,1},Fastest{}), "R8 no diagonal");
    auto slow = Navigator(Hall({"~~"})).find({0,0},{0,1},Fastest{});
    t.check(slow && slow->seconds == 4, "R9 pay for destination only");
    t.check(!nav.find({2,2},b,Fastest{}), "R10 cannot start on locked door");
    t.invalid([] { Hall broken({"..","."}); }, "R11 row lengths");
    t.invalid([] { Hall broken({"?"}); }, "R12 invalid symbol");
    t.check(allSmallMaps(), "R13 compare with Bellman-Ford on 625 maps");
    return t.finish();
}
