#pragma once

#include <iostream>
#include <random>

void solve_mortido(const Inputs& inputs, Solution& solution) {
    solution.reset();

    Inputs data = inputs;

    vector<size_t> indices(data.libraries.size());
    iota(indices.begin(), indices.end(), 0);
    auto rnd = std::default_random_engine(time(nullptr));
    shuffle(indices.begin(), indices.end(), rnd);

    int day = 0;
    for (auto lib_id:indices) {
        day += data.libraries[lib_id].signup;
        if (day >= data.D) {
            break;
        }
        solution.signups.push_back(lib_id);
        solution.books.emplace_back();

        data.libraries[lib_id].ready_day = day;

    }

    for (day = 0; day < data.D; day++) {
        for (int lib_index = 0; lib_index < solution.signups.size(); lib_index++) {
            auto &lib = data.libraries[solution.signups[lib_index]];
            if (lib.ready_day <= day) {
                int best_score = 0;
                int next_book = -1;
                for (int book_id:lib.books) {
                    if (data.scores[book_id] > best_score) {
                        best_score = data.scores[book_id];
                        next_book = book_id;
                    }
                }

                if (next_book != -1) {
                    solution.books[lib_index].push_back(next_book);
                    data.scores[next_book] = -1;
                }
            }
        }
    }

    eval_solution(solution, inputs);
}
