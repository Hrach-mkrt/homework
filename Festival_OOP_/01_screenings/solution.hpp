#pragma once
#include <algorithm>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

struct Screening {
    std::string id;
    int start;
    int finish;
    int score;
};

struct Plan {
    std::vector<Screening> films;
    int score = 0;
};

// Стратегия получает сеансы, уже отсортированные по времени окончания.
class SelectionRule {
public:
    virtual ~SelectionRule() = default;
    virtual std::vector<Screening> pick(const std::vector<Screening>& films,
                                        int gap) const = 0;
};

class MostFilms : public SelectionRule {
public:
    std::vector<Screening> pick(const std::vector<Screening>& films,
                                int gap) const override {
        std::vector<Screening> result;
        int available = 0;
        for (const auto& film : films) {
            if (film.start < available) continue;
            result.push_back(film);
            available = film.finish + gap;
        }
        return result;
    }
};

class BestScore : public SelectionRule {
public:
    std::vector<Screening> pick(const std::vector<Screening>& films,
                                int gap) const override {
        int n = static_cast<int>(films.size());
        std::vector<int> ends;
        std::vector<int> best(n + 1, 0), previous(n + 1, 0);

        for (int i = 1; i <= n; ++i) {
            const auto& film = films[i - 1];
            // Число ранних сеансов, после которых успеваем на текущий.
            auto it = std::upper_bound(ends.begin(), ends.end(), film.start - gap);
            previous[i] = static_cast<int>(it - ends.begin());
            int withFilm = best[previous[i]] + film.score;
            best[i] = std::max(best[i - 1], withFilm);
            ends.push_back(film.finish);
        }

        // При равенстве баллов оставляем уже найденный план.
        std::vector<Screening> result;
        int i = n;
        while (i > 0) {
            if (best[i] == best[i - 1]) {
                --i;
            } else {
                result.push_back(films[i - 1]);
                i = previous[i];
            }
        }
        std::reverse(result.begin(), result.end());
        return result;
    }
};

class Schedule {
    std::vector<Screening> films;
    int gap;
public:
    Schedule(const std::vector<Screening>& program, int pause)
        : films(program), gap(pause) {
        if (gap < 0 || gap > 1440 || films.size() > 10000)
            throw std::invalid_argument("Invalid schedule size or break");
        std::set<std::string> ids;
        for (const auto& f : films) {
            if (f.id.empty() || !ids.insert(f.id).second)
                throw std::invalid_argument("Missing or repeated ID");
            if (f.start < 0 || f.start >= f.finish || f.finish > 1440 ||
                f.score < 1 || f.score > 10000)
                throw std::invalid_argument("Invalid time or score");
        }
        std::sort(films.begin(), films.end(), [](const Screening& a, const Screening& b) {
            if (a.finish != b.finish) return a.finish < b.finish;
            if (a.start != b.start) return a.start < b.start;
            return a.id < b.id;
        });
    }

    Plan makePlan(const SelectionRule& rule) const {
        Plan result;
        result.films = rule.pick(films, gap);
        for (const auto& film : result.films) result.score += film.score;
        return result;
    }
};
