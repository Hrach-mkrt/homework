#include "solution.hpp"
#include "../test.hpp"
#include <map>

struct Report {
    std::optional<Fragment> byClips;
    std::optional<Fragment> byTime;
    long long count = 0;
};

Report analyze(const std::vector<Shot>& data, const std::vector<std::string>& tags) {
    BestCut a(BestCut::Criterion::Clips), b(BestCut::Criterion::Seconds);
    RangeCounter count;
    Timeline(data).scan(tags, {a,b,count});
    return {a.result(),b.result(),count.result()};
}

bool equal(const std::optional<Fragment>& a, const std::optional<Fragment>& b) {
    if (!a || !b) return !a && !b;
    return a->first == b->first && a->last == b->last && a->seconds == b->seconds;
}

// Для проверки коротких записей перебираем оба конца каждого отрезка.
Report reference(const std::vector<Shot>& data, const std::vector<std::string>& tags) {
    std::map<std::string,int> need;
    for (const auto& tag : tags) ++need[tag];
    Report out;
    int n = static_cast<int>(data.size());
    for (int start = 0; start < n; ++start) {
        std::map<std::string,int> found;
        long long sum = 0;
        for (int end = start; end < n && !data[end].cut(); ++end) {
            ++found[data[end].tag];
            sum += data[end].seconds;
            bool ok = true;
            for (const auto& pair : need)
                if (found[pair.first] < pair.second) ok = false;
            if (!ok) continue;
            ++out.count;
            Fragment f{start + 1,end + 1,sum};
            if (!out.byClips || f.length() < out.byClips->length()) out.byClips = f;
            if (!out.byTime || f.seconds < out.byTime->seconds) out.byTime = f;
        }
    }
    return out;
}

bool smallRecordings() {
    const std::vector<Shot> alphabet{{"A",1},{"B",2},{"A",5},{"CUT",0}};
    const std::vector<std::vector<std::string>> requests{{"A"},{"A","B"},{"A","A","B"}};
    for (int n = 0; n <= 5; ++n) {
        for (int code = 0; code < (1 << (2*n)); ++code) {
            std::vector<Shot> data;
            int k = code;
            for (int i = 0; i < n; ++i) {
                data.push_back(alphabet[k % 4]);
                k /= 4;
            }
            for (const auto& tags : requests) {
                Report r = analyze(data,tags), expected = reference(data,tags);
                if (r.count != expected.count || !equal(r.byClips,expected.byClips)
                    || !equal(r.byTime,expected.byTime)) return false;
            }
        }
    }
    return true;
}

int main() {
    Tests t;
    Report demo = analyze({{"stage",6},{"crowd",8},{"stage",5},{"CUT",0},
        {"stage",2},{"light",1},{"crowd",2},{"stage",2},{"banner",3}},
        {"stage","stage","crowd"});
    t.check(equal(demo.byClips,Fragment{1,3,19}), "M1 minimum number of clips");
    t.check(equal(demo.byTime,Fragment{5,8,7}), "M2 minimum duration");
    t.check(demo.count == 3, "M3 all ranges");
    t.check(analyze({{"A",1},{"CUT",0},{"B",1}},{"A","B"}).count == 0, "M4 cannot cross cut");
    t.check(analyze({{"A",1},{"B",2}},{"A","A"}).count == 0, "M5 missing copy");
    t.check(analyze({{"A",1}},{}).count == 0, "M6 empty request");
    t.check(!analyze({},{"A"}).byTime, "M7 empty recording");
    auto tie = analyze({{"A",1},{"B",1},{"A",1}},{"A","B"});
    t.check(equal(tie.byTime,Fragment{1,2,2}) && tie.count == 3, "M8 earliest tie");
    RangeCounter counter;
    Timeline film({{"A",1},{"A",1}});
    film.scan({"A"}, {counter});
    bool first = counter.result() == 3;
    film.scan({"B"}, {counter});
    t.check(first && counter.result() == 0, "M9 reset on second scan");
    t.invalid([] { Timeline({{"CUT",1}}); }, "M10 separator with duration");
    t.invalid([] { Timeline({{"A",0}}); }, "M11 zero duration");
    auto large = analyze(std::vector<Shot>(100000, {"A",86400}), {"A"});
    t.check(large.count == 5000050000LL, "M12 count exceeds 32 bits");
    t.check(smallRecordings(), "M13 compare with enumeration on 4095 cases");
    return t.finish();
}
