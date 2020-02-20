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
#include <unistd.h>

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

int main(int argc, char *argv[]) {
    srand(time(nullptr) ^ getpid());
    if (argc < 3) {
        cerr << argv[0] << " <input> <sol1> [... <solN>]" << endl;
        return 1;
    }
    string input_name = string(argv[1]);
    string ans_name = replace_ext(input_name, "out");

    Inputs inputs;
    read_input(inputs, input_name);

    Solution current;
    Solution best;
    read_solution(best, argv[2]);
    eval_solution(best, inputs);
    for(int i = 3; i < argc; i++) {
        if (read_solution(current, argv[i])) {
            eval_solution(current, inputs);
            if (current.score > best.score) {
                best = current;
            }
        }
    }

    cout << best.score;
    save_solution(best, ans_name);
    return 0;
}
