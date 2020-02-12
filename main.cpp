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

struct Solution {
    long long score = -1e10;

    void reset() {
        score = -1e10;
        // TODO: reset solution.
    }
};

struct Inputs {
    size_t N = 0;
    // TODO: inputs
};


void eval_solution(Solution &sol) {
    sol.score = 0;
    // TODO: calc solution score here.
}

void read_input(Inputs &inputs, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        cerr << "File " << filename << " not found" << endl;
        exit(1);
    }


    // TODO: read input from file.
    fin >> inputs.N;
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
        return false; // todo: check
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

void solve(const Inputs &inputs, Solution &solution) {
    solution.reset();

    /** EXAMPLE: FIND NEXT ELEMENT WITH MAX SCORE **/

    double max_score = 0.0;
    size_t max_score_element = -1;

#ifdef PARALLEL
    const int num_threads = 6;

#   pragma omp parallel for num_threads(num_threads) default(none) shared(inputs, max_score, max_score_element) if(num_threads>1)
#endif
    forn(i, inputs.N) {
        double score = i;
        if (score > max_score) {
#ifdef PARALLEL
#           pragma omp critical(max_element_set)
            if (score > max_score) {
#endif
                max_score = score;
                max_score_element = i;
#ifdef PARALLEL
            }
#endif
        }
    }

    // TODO: implement solving.

    eval_solution(solution);
}

string replace_ext(string s, const string &newExt) {
    string::size_type i = s.rfind('.', s.length());
    if (i != string::npos) {
        s.replace(i + 1, newExt.length(), newExt);
    }
    return s;
}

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
        solve(inputs, current);
        if (current.score > best.score) {
            cerr << "IMPROVED: " << input_name << " got " << current.score << ", was " << best.score << endl;
            best = current;
            save_solution(best, ans_name);
        } else {
            cerr << "failed to improve: " << input_name << " got " << current.score << ", was " << best.score << endl;
        }
    }
    return 0;
}
