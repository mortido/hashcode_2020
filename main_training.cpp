#include <omp.h>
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
#include <chrono>

using namespace std;

const int NUM_THREADS = 6;

#define forn(i, n) for (int i = 0; i < (int)(n); i++)

/******************** DATA TYPES ********************/

struct Solution {
    long long score = -1e10;

    std::vector<long> indices;

    void reset() {
        score = -1e10;
        indices.clear();
    }
};

struct Inputs {
    int M;
    size_t N = 0;
    std::vector<long> slices;
};

/******************** EVAL/SOLVE ********************/

void eval_solution(const Inputs &inputs, Solution &sol) {

    sol.score = 0;
    for (int index:sol.indices) {
        sol.score += inputs.slices[index];
    }

    if (sol.score > inputs.M) {
        sol.score = 0;
    }
}

#include <random>
#include <algorithm>
#include <iterator>
#include <iostream>

void solve_2(const Inputs &inputs, Solution &solution) {
//    solution.reset();
//    std::random_device rd;
//    std::mt19937 g(rd());
    auto s = inputs.slices;
//
//    std::shuffle(s.begin(), s.end(), g);

    long sum = 0;
    forn(i, inputs.N) {
        if ((sum + s[i]) <= inputs.M) {
            sum += s[i];
            solution.indices.push_back(i);
        }
    }

    solution.score = sum;
}

void solve(const Inputs &inputs, Solution &solution) {
    solution.reset();

    /** EXAMPLE: find next element with max score for greedy algorithm **/
    double max_score = 0.0;
    size_t max_score_element = -1;

#   pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(inputs, max_score, max_score_element) if(NUM_THREADS>1)
    forn(i, inputs.N) {
        double score = i;
        if (score > max_score) {
#           pragma omp critical(max_element_set)
            if (score > max_score) {
                max_score = score;
                max_score_element = i;
            }
        }
    }

    // TODO: implement solving.
    // TODO: implement optimization after solving?

    eval_solution(inputs, solution);
}

/******************** IO ********************/

void read_input(Inputs &inputs, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        cerr << "File " << filename << " not found" << endl;
        exit(1);
    }

    fin >> inputs.M >> inputs.N;
    inputs.slices.resize(inputs.N);

    forn (i, inputs.N) {
        fin >> inputs.slices[i];
    }

    fin.close();
}

void save_solution(const Solution &sol, const string &filename) {
    ofstream fout(filename);

    fout << sol.indices.size() << endl;
    forn (i, sol.indices.size()) {
        if (i > 0) {
            fout << " ";
        }
        fout << sol.indices[i];
    }
    fout.close();
}

bool read_solution(Solution &solution, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        return false;
    }

    int N;

    fin >> N;
    solution.indices.resize(N);
    forn (i, N) {
        fin >> solution.indices[i];
    }

    return true;
}

/******************** RUN SOLVER ********************/

string replace_ext(string s, const string &newExt) {
    string::size_type i = s.rfind('.', s.length());
    if (i != string::npos) {
        s.replace(i + 1, newExt.length(), newExt);
    }
    return s;
}

typedef std::chrono::high_resolution_clock Time;
//typedef std::chrono::milliseconds ms;
//typedef std::chrono::seconds sec;
typedef chrono::duration<float> sec;

int main(int argc, char *argv[]) {
    srand(time(nullptr));
    if (argc == 1) {
        cerr << "Please provide file name to solve" << endl;
        return 1;
    }
    string input_name = string(argv[1]);
    string ans_name = replace_ext(input_name, "out");

    Inputs inputs;
    cerr << "INPUTS...";
    read_input(inputs, input_name);
    cerr << " OK" << endl;

    Solution current;
    Solution best;
    cerr << "LOADING PREV SOLUTION...";
    if (read_solution(best, ans_name)) {
        eval_solution(inputs, best);
        cerr << " OK score:  " << best.score << endl;
    } else {
        cerr << " FAILED - doesn't exist" << endl;
    }

    cerr << endl << "SOLVING..." << endl;
    const int max_repeats = 10;
    forn(i, max_repeats) {
        auto t0 = Time::now();
        solve_2(inputs, current);
        auto t1 = Time::now();
        if (current.score > best.score) {
            cerr << "IMPROVED ";
            best = current;
            save_solution(best, ans_name);;
        } else {
            cerr << "    -    ";
        }
        cerr << input_name << " score: [" << best.score << " => " << current.score << "] ";
        auto time_sec = chrono::duration_cast<sec>(t1 - t0).count();
        cerr << " solve time: " << time_sec << "[sec] " << std::endl;
    }
    return 0;
}
