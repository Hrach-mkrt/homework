#include "solution.hpp"
#include "../test.hpp"

std::string titles(const Plan& plan) {
    std::string ids;
    for (const auto& film : plan.films) ids += film.id;
    return ids;
}

// Независимая проверка на маленьких программах. Перебираем все наборы
// и сравниваем каждую пару сеансов, не используя сортировку по окончанию.
bool compareWithEnumeration() {
    std::vector<Screening> pool = {{"A", 0, 8, 8}, {"B", 2, 4, 2}, {"C", 5, 9, 3},
        {"D", 10, 14, 4}, {"E", 0, 2, 1}, {"F", 6, 12, 9}, {"G", 14, 15, 2}};
    for (int mask = 0; mask < 128; ++mask) {
        std::vector<Screening> movies;
        for (int k = 0; k < 7; ++k)
            if (mask & (1 << k)) movies.push_back(pool[k]);
        for (int gap = 0; gap <= 2; ++gap) {
            int bestCount = 0, bestScore = 0;
            int n = static_cast<int>(movies.size());
            for (int choice = 0; choice < (1 << n); ++choice) {
                int count = 0, sum = 0;
                bool ok = true;
                for (int i = 0; i < n; ++i) {
                    if (!(choice & (1 << i))) continue;
                    ++count;
                    sum += movies[i].score;
                    for (int j = 0; j < i; ++j) {
                        if (!(choice & (1 << j))) continue;
                        const auto& a = movies[i];
                        const auto& b = movies[j];
                        if (a.finish + gap > b.start && b.finish + gap > a.start) ok = false;
                    }
                }
                if (ok) {
                    bestCount = std::max(bestCount, count);
                    bestScore = std::max(bestScore, sum);
                }
            }
            Schedule s(movies, gap);
            Plan byCount = s.makePlan(MostFilms{}), byScore = s.makePlan(BestScore{});
            if (static_cast<int>(byCount.films.size()) != bestCount || byScore.score != bestScore)
                return false;
            for (const Plan* plan : {&byCount, &byScore}) {
                int available = 0;
                for (const auto& f : plan->films) {
                    if (f.start < available) return false;
                    available = f.finish + gap;
                }
            }
        }
    }
    return true;
}

int main() {
    Tests t;
    MostFilms count;
    BestScore score;
    Schedule demo({{"A",600,720,10}, {"B",600,635,3}, {"C",640,680,4},
                   {"D",670,730,5}, {"E",725,760,4}}, 5);
    t.check(titles(demo.makePlan(count)) == "BCE" && demo.makePlan(count).score == 11,
            "S1 maximum count");
    t.check(titles(demo.makePlan(score)) == "AE" && demo.makePlan(score).score == 14,
            "S2 maximum score");
    t.check(Schedule({}, 10).makePlan(score).films.empty(), "S3 empty");
    t.check(titles(Schedule({{"A",0,1440,1}}, 5).makePlan(count)) == "A", "S4 all day");
    std::vector<Screening> pair = {{"B",15,30,7}, {"A",5,10,3}};
    t.check(titles(Schedule(pair, 5).makePlan(score)) == "AB", "S5 exact break");
    t.check(titles(Schedule(pair, 6).makePlan(score)) == "B", "S6 one minute short");
    t.check(titles(Schedule({{"B",1,3,5},{"A",1,3,5}},0).makePlan(score)) == "A",
            "S7 deterministic tie");
    t.check(titles(Schedule({{"X",0,2,2},{"Y",2,3,3}},0).makePlan(count)) == "XY",
            "S8 touching intervals");
    t.invalid([] { Schedule({{"A",0,5,1},{"A",6,7,2}},0); }, "S9 duplicate ID");
    t.invalid([] { Schedule({{"X",10,10,1}},0); }, "S10 zero duration");
    t.invalid([] { Schedule({},-1); }, "S11 negative gap");
    t.invalid([] { Schedule({{"X",0,1,0}},0); }, "S12 invalid score");
    t.check(compareWithEnumeration(), "S13 compare both strategies on 384 schedules");
    return t.finish();
}
