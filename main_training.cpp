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

    void reset() {
        score = -1e10;
        // TODO: reset solution if its critical for solve logic.
    }
};

struct Inputs {
    int M;
    size_t N = 0;
    // TODO: inputs
    std::vector<int> slices;
};

/******************** EVAL/SOLVE ********************/

void eval_solution(Solution &sol) {
    sol.score = static_cast<long long>(rand());
    // TODO: calc solution score here.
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

    eval_solution(solution);
}

/******************** IO ********************/

void read_input(Inputs &inputs, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        cerr << "File " << filename << " not found" << endl;
        exit(1);
    }

    // TODO: read input from file.
    fin >> inputs.M >> inputs.N;
    inputs.slices.resize(inputs.N);

    forn (i, inputs.N) {
      fin >> inputs.slices[i];
    }

    // TODO: print statistics to cerr
    fin.close();
}

void save_solution(const Solution &sol, const string &filename) {
    ofstream fout(filename);

    // TODO: output solution to fout.
    //    fout << sol << endl;
    fout.close();
}

bool read_solution(Solution &solution, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        return false;
    }

    string buf;
    while (getline(fin, buf)) {
        istringstream iss(buf);
        // TODO: read solution from fin.
//        int f1, f2;
//        iss >> f1;
//        if (iss >> f2) {
//            sol.order.push_back(Slide{f1, f2, getTags({f1, f2})});
//        } else {
//            sol.order.push_back(Slide{f1, -1, photos[f1].tags});
//        }
    }

    eval_solution(solution);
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
        cerr << " OK score:  " << best.score << endl;
    } else {
        cerr << " FAILED - doesn't exist" << endl;
    }

    cerr << endl << "SOLVING..." << endl;
    const int max_repeats = 10;
    forn(i, max_repeats) {
        auto t0 = Time::now();
        solve(inputs, current);
        auto t1 = Time::now();
        if (current.score > best.score) {
            cerr << "IMPROVED ";
            best = current;
            save_solution(best, ans_name);
        } else {
            cerr << "    -    ";
        }
        cerr << input_name << " score: [" << best.score << " => " << current.score << "] ";
        auto time_sec = chrono::duration_cast<sec>(t1 - t0).count();
        cerr << " solve time: " << time_sec << "[sec] " << std::endl;
    }
    return 0;
}
