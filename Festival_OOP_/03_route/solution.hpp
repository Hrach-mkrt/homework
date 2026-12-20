#pragma once
#include <algorithm>
#include <functional>
#include <optional>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Cell {
    int row;
    int col;
    bool operator==(const Cell& other) const {
        return row == other.row && col == other.col;
    }
};

struct Route {
    std::vector<Cell> path;
    int seconds = 0;
    int steps() const { return static_cast<int>(path.size()) - 1; }
};

class Hall {
    std::vector<std::string> grid;
public:
    explicit Hall(const std::vector<std::string>& map) : grid(map) {
        if (grid.empty() || grid[0].empty() || grid.size() > 200 || grid[0].size() > 200)
            throw std::invalid_argument("Invalid dimensions");
        for (const auto& row : grid)
            if (row.size() != grid[0].size() || row.find_first_not_of(".#~KD") != std::string::npos)
                throw std::invalid_argument("Invalid row or cell");
    }

    int rows() const { return static_cast<int>(grid.size()); }
    int cols() const { return static_cast<int>(grid[0].size()); }

    // За пределами зала движение также запрещено.
    char tile(Cell p) const {
        if (p.row < 0 || p.row >= rows() || p.col < 0 || p.col >= cols()) return '#';
        return grid[p.row][p.col];
    }

    bool canEnter(Cell p, bool pass) const {
        char ch = tile(p);
        return ch != '#' && (ch != 'D' || pass);
    }

    int seconds(Cell p) const { return tile(p) == '~' ? 4 : 1; }
};

class CostRule {
public:
    virtual ~CostRule() = default;
    virtual int cost(int seconds) const = 0;
};

class FewestSteps : public CostRule {
public:
    int cost(int) const override { return 1; }
};

class Fastest : public CostRule {
public:
    int cost(int seconds) const override { return seconds; }
};

class Navigator {
    Hall hall;

    // На клетку приходится два номера. Нечётный номер означает наличие пропуска.
    int index(Cell p, bool pass) const {
        return 2 * (p.row * hall.cols() + p.col) + (pass ? 1 : 0);
    }

    Cell position(int id) const {
        return {(id / 2) / hall.cols(), (id / 2) % hall.cols()};
    }

    Route restore(int finish, const std::vector<int>& parent) const {
        Route result;
        for (int id = finish; id != -1; id = parent[id]) {
            Cell p = position(id);
            result.path.push_back(p);
            if (parent[id] != -1) result.seconds += hall.seconds(p);
        }
        std::reverse(result.path.begin(), result.path.end());
        return result;
    }

public:
    explicit Navigator(const Hall& map) : hall(map) {}

    std::optional<Route> find(Cell start, Cell goal, const CostRule& rule) const {
        if (!hall.canEnter(start, false) || hall.tile(goal) == '#') return std::nullopt;
        int n = 2 * hall.rows() * hall.cols();
        std::vector<int> distance(n, 1000000000), parent(n, -1);
        using Entry = std::pair<int, int>; // цена пути, номер состояния
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
        int first = index(start, hall.tile(start) == 'K');
        distance[first] = 0;
        pending.push({0, first});
        const Cell directions[] = {{0,1},{1,0},{0,-1},{-1,0}};

        while (!pending.empty()) {
            auto [cost, id] = pending.top();
            pending.pop();
            if (cost != distance[id]) continue; // В очереди осталась более дорогая запись.
            Cell current = position(id);
            if (current == goal) return restore(id, parent);
            bool pass = id % 2 == 1;
            for (Cell delta : directions) {
                Cell next{current.row + delta.row, current.col + delta.col};
                if (!hall.canEnter(next, pass)) continue;
                int nextId = index(next, pass || hall.tile(next) == 'K');
                int candidate = cost + rule.cost(hall.seconds(next));
                if (candidate < distance[nextId]) {
                    distance[nextId] = candidate;
                    parent[nextId] = id;
                    pending.push({candidate, nextId});
                }
            }
        }
        return std::nullopt;
    }
};
