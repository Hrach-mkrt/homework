#pragma once
#include <algorithm>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

struct Gear {
    std::string id;
    int weight;
    int fee;
    int score;
};

struct Category {
    std::string name;
    bool required;
    std::vector<Gear> options;
};

struct Kit {
    std::vector<Gear> items;
    int weight = 0;
    int fee = 0;
    int score = 0;

    void add(const Gear& g) {
        items.push_back(g);
        weight += g.weight;
        fee += g.fee;
        score += g.score;
    }
};

// Один слой таблицы для заданного числа уже обработанных категорий.
class ScoreTable {
    std::vector<std::vector<int>> cells;
public:
    ScoreTable(int weight, int money, int initial)
        : cells(weight + 1, std::vector<int>(money + 1, initial)) {}

    int get(int w, int b) const { return cells[w][b]; }

    void improve(int w, int b, int value) {
        cells[w][b] = std::max(cells[w][b], value);
    }
};

class KitPlanner {
    std::vector<Category> groups;

    // -1 означает, что при этих ограничениях набора не существует.
    static int withItem(const ScoreTable& before, int w, int b, const Gear& g) {
        if (g.weight > w || g.fee > b) return -1;
        int previous = before.get(w - g.weight, b - g.fee);
        return previous < 0 ? -1 : previous + g.score;
    }

    Kit restore(const std::vector<ScoreTable>& tables, int w, int b) const {
        Kit kit;
        for (std::size_t i = groups.size(); i > 0; --i) {
            const Category& group = groups[i - 1];
            int target = tables[i].get(w, b);
            const auto& before = tables[i - 1];
            if (!group.required && target == before.get(w, b)) continue;
            for (const Gear& g : group.options) {
                if (withItem(before, w, b, g) != target) continue;
                kit.add(g);
                w -= g.weight;
                b -= g.fee;
                break;
            }
        }
        std::reverse(kit.items.begin(), kit.items.end());
        return kit;
    }

public:
    explicit KitPlanner(const std::vector<Category>& catalog) : groups(catalog) {
        if (groups.size() > 16) throw std::invalid_argument("Too many groups");
        std::set<std::string> names, ids;
        for (const auto& group : groups) {
            if (group.name.empty() || !names.insert(group.name).second || group.options.size() > 10)
                throw std::invalid_argument("Invalid group");
            for (const auto& g : group.options) {
                if (g.id.empty() || !ids.insert(g.id).second || g.weight < 1 ||
                    g.weight > 1000 || g.fee < 0 || g.fee > 10000 ||
                    g.score < 0 || g.score > 10000)
                    throw std::invalid_argument("Invalid equipment");
            }
        }
    }

    std::optional<Kit> choose(int capacity, int budget) const {
        if (capacity < 0 || capacity > 50 || budget < 0 || budget > 200)
            throw std::invalid_argument("Invalid limits");

        std::vector<ScoreTable> tables;
        tables.reserve(groups.size() + 1);
        // Пустой набор допустим при любых неотрицательных лимитах.
        tables.emplace_back(capacity, budget, 0);
        for (const auto& group : groups) {
            const auto& before = tables.back();
            ScoreTable next(capacity, budget, -1);
            for (int w = 0; w <= capacity; ++w) {
                for (int b = 0; b <= budget; ++b) {
                    if (!group.required) next.improve(w, b, before.get(w, b));
                    // Все альтернативы читают только предыдущий слой.
                    for (const auto& g : group.options)
                        next.improve(w, b, withItem(before, w, b, g));
                }
            }
            tables.push_back(next);
        }
        if (tables.back().get(capacity, budget) < 0) return std::nullopt;
        return restore(tables, capacity, budget);
    }
};
