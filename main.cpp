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

#define forn(i, n) for (int i = 0; i < static_cast<int>(n); i++)

/******************** DATA TYPES ********************/


struct Solution {
    long long score = -1e10;

    int A = 0;
    vector<int> signups;
    vector<vector<int>> books;

    void reset() {
        signups.clear();
        books.clear();
        A = 0;
        score = 0;
    }
};

struct Library {
    int id = 0;
    unordered_set<int> books;
    int signup = 0;
    int throughput = 0;

    int ready_day = -1;
};

struct Inputs {
    size_t B = 0, L = 0, D = 0;

    vector<int> scores;
    vector<Library> libraries;
};

/******************** EVAL/SOLVE ********************/

void eval_solution(Solution &sol, const Inputs &inputs) {
  sol.score = 0ll;

  size_t total_signup = 0;

  unordered_set<int> scanned {};

  for (size_t i = 0; i < sol.signups.size(); ++i) {
    int id = sol.signups[i];
    const auto& lib = inputs.libraries[id];
    total_signup += lib.signup;
    int days_left = static_cast<int>(inputs.D) - total_signup;
    size_t books_to_deliver = days_left * lib.throughput;

    auto& books = sol.books[i];

    int min_books = std::min(books_to_deliver, books.size());

    for (int j = 0; j < min_books; ++j) {
      int book_id = books[j];
      if (scanned.count(book_id) > 0) {
        continue;
      }

      scanned.insert(book_id);
      sol.score += inputs.scores[book_id];
    }
  }
}

void solve(const Inputs &inputs, Solution &solution) {
    solution.reset();

    /** EXAMPLE: find next element with max score for greedy algorithm **/
    double max_score = 0.0;
    size_t max_score_element = -1;

#   pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(inputs, max_score, max_score_element) if(NUM_THREADS>1)
    forn(i, inputs.L) {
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

    eval_solution(solution, inputs);
}

/******************** IO ********************/

void read_input(Inputs &inputs, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        cerr << "FILED: File " << filename << " not found" << endl;
        exit(1);
    }

    fin >> inputs.B;
    fin >> inputs.L;
    fin >> inputs.D;

    inputs.scores.resize(inputs.B);
    forn(i, inputs.B) {
        fin >> inputs.scores[i];
    }

    inputs.libraries.resize(inputs.L);
    forn(i, inputs.L) {
        size_t b;
        fin >> b;
        inputs.libraries[i].books.clear();
        fin >> inputs.libraries[i].signup;
        fin >> inputs.libraries[i].throughput;

        inputs.libraries[i].id = i;

        forn(j, b) {
            int id;
            fin >> id;
            inputs.libraries[i].books.insert(id);
        }
    }

    fin.close();
}

void save_solution(const Solution &sol, const string &filename) {
    ofstream fout(filename);

    int zeroes = 0;
    forn(i, sol.signups.size()) {
        if (sol.books[i].size() == 0) {
            zeroes++;
        }
    }

    fout << sol.signups.size() - zeroes << endl;
    forn(i, sol.signups.size()) {
        if (sol.books[i].size() == 0) {
            continue;
        }

        fout << sol.signups[i] << " ";
        fout << sol.books[i].size();
        fout << endl;

        forn(j, sol.books[i].size()) {
            if (j) {
                fout << " ";
            }
            fout << sol.books[i][j];
        }
        if (sol.books[i].size() > 0) {
            fout << endl;
        }
    }

    fout.close();
}

bool read_solution(Solution &solution, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        return false;
    }

    fin >> solution.A;
    solution.signups.resize(solution.A);
    solution.books.resize(solution.A);

    forn(i, solution.A) {
        fin >> solution.signups[i];
        int n;
        fin >> n;
        solution.books[i].resize(n);

        forn(j, n) {
            fin >> solution.books[i][j];
        } 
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
typedef chrono::duration<float> sec;

#include "core2duo.h"
#include "kuddai.h"
#include "mortido.h"

int main(int argc, char *argv[]) {
    srand(time(nullptr));
    if (argc == 1) {
        cerr << "Please provide file name to solve" << endl;
        return 1;
    }
    string input_name = string(argv[1]);
    string ans_name = replace_ext(input_name, "out");

    Inputs inputs;
    cerr << "INPUTS... ";
    read_input(inputs, input_name);
    cerr << "OK" << endl;

    Solution current;
    Solution best;
    cerr << "LOADING PREV SOLUTION... ";
    if (read_solution(best, ans_name)) {
        cerr << "OK" << endl;
        cerr << "EVALUATING PREV SOLUTION... ";
        eval_solution(best, inputs);
        cerr << "score: " << best.score << endl;
    } else {
        cerr << "FAILED: doesn't exist" << endl;
    }

    cerr << endl << "SOLVING..." << endl;
    const int max_repeats = 1;
    forn(i, max_repeats) {
        auto t0 = Time::now();
        solve_core2duo(inputs, current);
        eval_solution(current, inputs);
        auto t1 = Time::now();
        long long old_score = best.score;
        if (current.score > best.score) {
            cerr << "IMPROVED ";
            best = current;
            save_solution(best, ans_name);
        } else {
            cerr << "    -    ";
        }
        cerr << input_name << " score: [" << old_score << " => " << current.score << "] ";
        auto time_sec = chrono::duration_cast<sec>(t1 - t0).count();
        cerr << " solve time: " << time_sec << "[sec] " << std::endl;
    }
    return 0;
}
