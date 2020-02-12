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

#ifdef PARALLEL
    const int num_threads = 6;
#else
    const int num_threads = 1;
    const int MAX_CNT = 600;
#endif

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
    read_input(inputs, input_name);
    cerr << "input ok" << endl;

    Solution current;
    Solution best;
    if (read_solution(best, ans_name)) {
        cerr << "read solution with score " << best.score << endl;
    } else {
        cerr << "no previous solution was found" << endl;
    }

    const int max_repeats = 1;
    forn(i, max_repeats) {
        solve(inputs, current);
        if (current.score > best.score) {
            cerr << input_name << " IMPROVED: got " << current.score << ", was " << best.score << endl;
            best = current;
            save_solution(best, ans_name);
        } else {
            cerr << input_name << " not improved: got " << current.score << ", was " << best.score << endl;
        }
    }
    return 0;
}
