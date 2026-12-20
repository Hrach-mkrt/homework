#pragma once
#include <functional>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct Shot {
    std::string tag;
    int seconds;
    bool cut() const { return tag == "CUT"; }
};

struct Fragment {
    int first; // Номера клипов и разделителей начинаются с 1.
    int last;
    long long seconds;
    int length() const { return last - first + 1; }
};

class Coverage {
    std::unordered_map<std::string, int> need;
    int missing = 0;
public:
    explicit Coverage(const std::vector<std::string>& request) {
        for (const auto& tag : request) {
            if (tag.empty() || tag == "CUT") throw std::invalid_argument("Invalid tag");
            ++need[tag];
            ++missing;
        }
    }

    void include(const std::string& tag) {
        auto it = need.find(tag);
        if (it == need.end()) return;
        if (it->second > 0) --missing;
        --it->second;
    }

    void remove(const std::string& tag) {
        auto it = need.find(tag);
        if (it == need.end()) return;
        ++it->second;
        if (it->second > 0) ++missing;
    }

    bool redundant(const std::string& tag) const {
        auto it = need.find(tag);
        return it == need.end() || it->second < 0;
    }

    bool complete() const { return missing == 0; }
};

// Для каждой правой границы сообщаем самый узкий подходящий отрезок
// и число всех допустимых начал в текущем блоке.
class MatchObserver {
public:
    virtual ~MatchObserver() = default;
    virtual void reset() = 0;
    virtual void onMatch(const Fragment& narrowest, int starts) = 0;
};

class BestCut : public MatchObserver {
public:
    enum class Criterion { Clips, Seconds };

private:
    Criterion criterion;
    std::optional<Fragment> best;
    long long value(const Fragment& f) const {
        return criterion == Criterion::Clips ? f.length() : f.seconds;
    }

public:
    explicit BestCut(Criterion by) : criterion(by) {}
    void reset() override { best.reset(); }

    void onMatch(const Fragment& f, int) override {
        if (!best || value(f) < value(*best)) best = f;
    }

    std::optional<Fragment> result() const { return best; }
};

class RangeCounter : public MatchObserver {
    long long total = 0;
public:
    void reset() override { total = 0; }
    void onMatch(const Fragment&, int starts) override { total += starts; }
    long long result() const { return total; }
};

class Timeline {
    std::vector<Shot> shots;
public:
    explicit Timeline(const std::vector<Shot>& recording) : shots(recording) {
        if (shots.size() > 100000) throw std::invalid_argument("Recording too long");
        for (const auto& s : shots) {
            if (s.tag.empty() || (s.cut() ? s.seconds != 0 : s.seconds < 1 || s.seconds > 86400))
                throw std::invalid_argument("Invalid clip or separator");
        }
    }

    void scan(const std::vector<std::string>& request,
              std::initializer_list<std::reference_wrapper<MatchObserver>> observers) const {
        if (request.size() > 100000) throw std::invalid_argument("Request too large");
        Coverage window(request);
        for (MatchObserver& observer : observers) observer.reset();
        if (request.empty()) return;

        int left = 0, blockStart = 0;
        long long duration = 0;
        for (int right = 0; right < static_cast<int>(shots.size()); ++right) {
            const Shot& s = shots[right];
            if (s.cut()) {
                // Возвращаем счётчики в исходное состояние без пересоздания таблицы.
                while (left < right) {
                    window.remove(shots[left].tag);
                    ++left;
                }
                blockStart = left = right + 1;
                duration = 0;
                continue;
            }

            window.include(s.tag);
            duration += s.seconds;
            if (!window.complete()) continue;
            while (window.redundant(shots[left].tag)) {
                window.remove(shots[left].tag);
                duration -= shots[left].seconds;
                ++left;
            }

            Fragment narrowest{left + 1, right + 1, duration};
            int starts = left - blockStart + 1;
            for (MatchObserver& observer : observers) observer.onMatch(narrowest, starts);
        }
    }
};
