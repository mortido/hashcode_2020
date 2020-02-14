#define PARALLEL

#ifdef PARALLEL
#include <omp.h>
#endif

#include <cstdio>
#include <vector>
#include <cmath>
#include <set>
#include <map>
#include <algorithm>
#include <atomic>
#include <unordered_set>
#include <unordered_map>
#include <cstring>
#include <string>
#include <iterator>
#include <iostream>
#include <fstream>
#include <cassert>
#include <sstream>
#include <memory.h>

using namespace std;

#define forn(i, n) for (int i = 0; i < (int)(n); i++)
typedef long long ll;
typedef pair<int, int> pii;
typedef long double ld;
typedef vector<int> Tags;

int task = -1;
unordered_map<int, int> mean_tags {
        {3, 10},
        {4, 19}
};

struct Photo {
    int tp;  // 0 -- horizontal
    Tags tags;
    int unique;
};

struct Slide {
    int first;
    int second;
    Tags tags;
};

struct Solution {
    long long score = -1e18;

    vector<Slide> order;
};

string input_name;
string ans_name;
string opt_name;
Solution best;
int N;
vector<Photo> photos;

Tags operator|(const Tags& a, const Tags& b) {
    Tags res;
    size_t ia = 0;
    size_t ib = 0;
    while (ia < a.size() || ib < b.size()) {
        if (ia == a.size()) res.push_back(b[ib++]);
        else if (ib == b.size()) res.push_back(a[ia++]);
        else if (a[ia] == b[ib]) {
            res.push_back(a[ia]);
            ia++, ib++;
        } else if (a[ia] < b[ib]) res.push_back(a[ia++]);
        else res.push_back(b[ib++]);
    }
    return res;
}

int operator&(const Tags& a, const Tags& b) {
    int res = 0;
    size_t ia = 0;
    size_t ib = 0;
    while (ia < a.size() && ib < b.size()) {
        if (a[ia] == b[ib]) {
            res++;
            ia++, ib++;
        } else if (a[ia] < b[ib]) ia++;
        else ib++;
    }
    return res;
}

struct Indexer {
    map<string, int> mm;
    map<int, int> cnt;

    int get(string key) {
        if (mm.find(key) != mm.end()) return mm[key];
        int id = mm.size();
        mm[key] = id;
        return id;
    }

    bool isUnique(const int tag) const {
        auto it = cnt.find(tag);
        if (it == cnt.end())
            throw runtime_error("Oh no no no");
        return it->second == 1;
    }
};

Tags getTags(const pii& indices) {
    if (indices.second == -1) return photos[indices.first].tags;
    return photos[indices.first].tags | photos[indices.second].tags;
}

int getScoreForTags(const Tags& a, const Tags& b) {
    const int common = a & b;
    return min(
            min(int(a.size()) - common, common),
            int(b.size()) - common
    );
}

void fillScore(Solution& sol) {
    sol.score = 0;
    for (size_t i = 1; i < sol.order.size(); ++i) {
        sol.score += getScoreForTags(sol.order[i].tags, sol.order[i - 1].tags);
    }
}

void printSolution(const Solution& sol) {
    ofstream fout(ans_name);
    fout << sol.order.size() << endl;
    for (const auto& p : sol.order) {
        fout << p.first;
        if (p.second != -1) fout << " " << p.second;
        fout << endl;
    }
}

std::map<int, std::vector<int>> photos_that_contain_tag;

void fillPhotosThatContainTag2(const std::vector<Slide>& p) {
    photos_that_contain_tag.clear();
    for (int i = 0; i < static_cast<int>(p.size()); ++i) {
        const auto& slide = p[i];
        for (const int tag : slide.tags) {
            photos_that_contain_tag[tag].push_back(i);
        }
    }
}

void readInput() {
    ifstream fin(input_name);
    if (!fin) {
        std::cerr << "File " << input_name << " not found" << std::endl;
        exit(1);
    }

    Indexer indexer;

    fin >> N;
    photos.resize(N);
    forn(i, N) {
        int ntags;
        string buf;
        fin >> buf >> ntags;
        photos[i].tp = buf[0] == 'V';
        photos[i].tags.clear();
        photos[i].unique = 0;
        forn(j, ntags) {
            fin >> buf;
            photos[i].tags.push_back(indexer.get(buf));
        }
        sort(photos[i].tags.begin(), photos[i].tags.end());
    }

    size_t total_tags = 0;
    forn(i, N) {
        total_tags += photos[i].tags.size();
        for (const int tag : photos[i].tags) {
            ++indexer.cnt[tag];
        }
    }

    forn(i, N) {
        const auto tags = photos[i].tags;
        for (const int tag : tags) {
            if (indexer.isUnique(tag)) {
                ++photos[i].unique;
                // photos[i].tags.erase(tag);
            }
        }
    }

    size_t total_unique = 0;
    forn(i, N) {
        total_unique += photos[i].unique;
    }

    std::cerr << "Total tags: " << total_tags << std::endl;
    std::cerr << "Total unique tags: " << total_unique << std::endl;
}

Solution readSolution() {
    ifstream fin(ans_name);
    Solution sol;

    string buf;
    while (getline(fin, buf)) {
        istringstream iss(buf);
        int f1, f2;
        iss >> f1;
        if (iss >> f2) {
            sol.order.push_back(Slide{f1, f2, getTags({f1, f2})});
        } else {
            sol.order.push_back(Slide{f1, -1, photos[f1].tags});
        }
    }

    fillScore(sol);

    return sol;
}

// std::unordered_map<std::pair<int, int>, int> common;

void prepare() {


}

int getScoreIn(const vector<Slide>& order, const Slide& slide, int index) {
    int res = 0;
    if (index > 0) res += getScoreForTags(slide.tags, order[index - 1].tags);
    if (index + 1 < (int)order.size()) res += getScoreForTags(slide.tags, order[index + 1].tags);
    return res;
}

vector<pii> min_int_V_pairs;
bool min_int_filled = false;

void fillPairVertical() {
    min_int_V_pairs.clear();

    vector<int> used(N, 0);
    size_t vert_count = 0;

    forn(i, N) {
        if (photos[i].tp == 0) continue;
        vert_count++;
        if (used[i]) continue;

        int best_score = 1e9;
        int best_count = 1e9;
        int best_id = -1;
        for (int j = i + 1; j < N; j++) {
            if (photos[j].tp == 0) continue;
            if (used[j]) continue;

            int intersection = photos[i].tags & photos[j].tags;
            if (intersection <= best_score) {
                best_score = intersection;
                if (intersection == 0 && mean_tags.count(task)) {
                    int mean = mean_tags[task];
                    int diff = abs(static_cast<int>(photos[i].tags.size() + photos[j].tags.size()) - mean);
                    if (diff < best_count) {
                        best_count = diff;
                        best_id = j;
                        continue;
                    }
                }
                best_id = j;
            }
        }

        assert(best_id != -1);
        min_int_V_pairs.emplace_back(i, best_id);
        used[best_id] = 1;

        if (i % 1000 == 0) {
            cout << "pairing " << i << endl;
        }
    }

    assert(vert_count == min_int_V_pairs.size() * 2);
    min_int_filled = true;
}

void cacheFillPairVertical() {
    ifstream fin(input_name + "_cache");
    if (!fin) {
        cout << "Not found in cache" << endl;
        fillPairVertical();

        ofstream fout(input_name + "_cache");
        fout << min_int_V_pairs.size() << endl;
        for (const auto& p : min_int_V_pairs) {
            fout << p.first << " " << p.second << endl;
        }
        return;
    }

    cout << "Found in cache" << endl;
    min_int_V_pairs.clear();
    int n;
    fin >> n;
    forn(i, n) {
        int a, b;
        fin >> a >> b;
        min_int_V_pairs.emplace_back(a, b);
    }
}

Solution solve() {
    Solution res;

    vector<int> ind;
    forn(i, N) ind.push_back(i);
    random_shuffle(ind.begin(), ind.end());
    vector<Slide> p;

    if (!min_int_filled) {
        p.push_back(Slide{-1, -1, {}});
        forn(iii, N) {
            int i = ind[iii];
            if (photos[i].tp == 1) {
                if (p.back().first == -1) p.back().first = i;
                else {
                    p.back().second = i;
                    p.push_back(Slide{-1, -1, {}});
                }
            }
        }
        p.pop_back();
    } else {
        for (const auto& P : min_int_V_pairs) {
            p.push_back(Slide{P.first, P.second, {}});
        }
    }

    forn(iii, N) {
        int i = ind[iii];
        if (photos[i].tp == 0) p.push_back(Slide{i, -1, {}});
    }

    for (auto& slide : p) slide.tags = getTags({slide.first, slide.second});

    random_shuffle(p.begin(), p.end());

    fillPhotosThatContainTag2(p);

    vector<Slide> pp = {p.front()};
    vector<bool> used(N, false);
    used[0] = true;

    std::set<int> all;
    for (int i = 1; i < static_cast<int>(p.size()); ++i)
        all.insert(i);

    cerr << "p ok, size = " << p.size() << endl;


#ifdef PARALLEL
    const int num_threads = 12;
#else
    const int num_threads = 1;
    const int MAX_CNT = 600;
#endif
    std::cerr << "num_threads: " << num_threads << std::endl;
    for (int it = 1; it + 1 < static_cast<int>(p.size()); it++) {
        if (it % 1000 == 0) cerr << it << endl;
        vector<int> cbj(num_threads, -1);
        vector<int> cbestScore(num_threads, -1);

        const auto& tags = pp.back().tags;

        std::atomic<int> cnt{0};
#ifdef PARALLEL
#pragma omp parallel for num_threads(num_threads)
#endif
        for (int ttt = 0; ttt < static_cast<int>(tags.size()); ++ttt) {
            const int tag = tags[ttt];
#ifdef PARALLEL
            const int cur_thread = omp_get_thread_num();
#else
            const int cur_thread = 0;
#endif
            for (int photo : photos_that_contain_tag[tag]) {
                if (used[photo])
                    continue;
                int curScore = getScoreForTags(tags, p[photo].tags);
                if (curScore > cbestScore[cur_thread]) {
                    cbestScore[cur_thread] = curScore;
                    cbj[cur_thread] = photo;
                }
#ifndef PARALLEL
                ++cnt;
                if (cnt == MAX_CNT) {
                    break;
                }
#endif
            }
#ifndef PARALLEL
            if (cnt == MAX_CNT) {
                break;
            }
#endif
        }

        int bj = -1;
        int bestScore = -1;

        for (int i = 0; i < num_threads; ++i) {
            if (cbestScore[i] > bestScore) {
                bestScore = cbestScore[i];
                bj = cbj[i];
            }
        }

        if (bj == -1) {
            //std::cerr << "At iteration " << it << " nothing is found" << std::endl;
            if (all.empty()) {
                break;
            }
            bj = *all.begin();
        }

        pp.push_back(p.at(bj));
        used[bj] = true;
        all.erase(bj);

        const auto tags2 = pp.back().tags;
        for (int tag : tags2) {
            photos_that_contain_tag[tag].erase(std::find(photos_that_contain_tag[tag].begin(),
                                                         photos_that_contain_tag[tag].end(),
                                                         bj));
        }
    }

    res.order = pp;
    fillScore(res);

    bool swapped = true;
    while (swapped) {
        swapped = false;
        forn(it, 1901) {
            int wasScore = res.score;
            int j1 = rand() % p.size();
            int j2 = rand() % p.size();
            if (abs(j1 - j2) <= 1) continue;
            int newScore = wasScore
                           - getScoreIn(res.order, res.order[j1], j1)
                           - getScoreIn(res.order, res.order[j2], j2)
                           + getScoreIn(res.order, res.order[j1], j2)
                           + getScoreIn(res.order, res.order[j2], j1);
            if (newScore > wasScore) {
                swap(res.order[j1], res.order[j2]);
                res.score = newScore;
                swapped = true;
                cerr << "Swapped! Score is " << res.score << endl;
            }
        }
    }

    return res;
}

int main(int argc, char* argv[]) {
    srand(time(0));
    if (argc == 1) {
        std::cerr << "Please provide file name to solve" << std::endl;
        return 1;
    }
    input_name = string(argv[1]);

    if (argc == 3) {
        task = atoi(argv[2]);
    }
    ans_name = input_name.substr(0, input_name.size() - 3) + "ans";
    opt_name = input_name.substr(0, input_name.size() - 3) + "opt";

    prepare();

    readInput();
    cerr << "input ok\n";
    best = readSolution(); // <-- uncomment when there will be output file
    cerr << "read solution with score " << best.score << endl;

    cacheFillPairVertical();

    while (true) {
        Solution cur = solve();
        if (cur.score > best.score) {
            cerr << input_name << " improved case: got " << cur.score << ", was " << best.score << endl;
            best = std::move(cur);
            printSolution(best);
        } else {
            cerr << input_name << " case not improved: got " << cur.score << ", was " << best.score << endl;
        }
        // break;
    }
    return 0;
}