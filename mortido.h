#pragma once

#include <iostream>
#include <random>

void solve_mortido(const Inputs &inputs, Solution &solution) {
    static int id = 0;
    id++;
    solution.reset();

    Inputs data = inputs;

    vector<size_t> indices(data.libraries.size());
    iota(indices.begin(), indices.end(), 0);
    std::mt19937 rnd(time(0) ^ id);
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
//#               pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(data, lib, best_score, next_book) if(NUM_THREADS>1)
                for (size_t i = 0; i < lib.books.size(); i++) {
                    int book_id = lib.books_v[i];
//                    if (data.scores[book_id] > best_score) {
//#                       pragma omp critical(max_element_set)
                    if (data.scores[book_id] > best_score) {
                        best_score = data.scores[book_id];
                        next_book = book_id;
                    }
//                    }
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


void solve_mortido_2(const Inputs &inputs, Solution &solution) {
    static int id = 0;
    id++;
    solution.reset();

    Inputs data = inputs;
    vector<double> book_score(data.B);
    vector<int> book_counter(data.B, 0);
# pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(data, book_counter) if(NUM_THREADS>1)
    for (size_t li = 0; li < data.L; li++) {
        auto &lib = data.libraries[li];
        for (int book:lib.books_v) {
            book_counter[book]++;
        }
    }

    for (size_t bi = 0; bi < data.B; bi++) {
        book_score[bi] = data.scores[bi];// / static_cast<double>( book_counter[bi]);
    }

    vector<double> lib_score(data.L, 0.0);
    vector<bool> bb(data.B, true);

    vector<size_t> indices(data.libraries.size());
    iota(indices.begin(), indices.end(), 0);
    std::mt19937 rnd(time(0) ^ id);
    shuffle(indices.begin(), indices.end(), rnd);


    int day_to_signup = 0;
    for (int day = 0; day < data.D; day++) {
        if(day_to_signup==0) {
# pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(data, bb, book_counter, day, lib_score, book_score) if(NUM_THREADS>1)
            for (size_t li = 0; li < data.L; li++) {
                if(lib_score[li]<0){
                    continue;
                }
                auto &lib = data.libraries[li];
                std::sort(lib.books_v.begin(), lib.books_v.end(), [&book_score](const int a, const int b) {
                    return book_score[a] > book_score[b];
                });
                double score = 0;
                double t=0;
                for (int j = 0; j < lib.books_v.size() && j < data.D - day - lib.signup; j++) { //
                    if (book_score[lib.books_v[j]] > 0) {
                        score += book_score[lib.books_v[j]];

                    }
                    t++;
                }

                lib_score[li] = score ;// static_cast<double>(lib.signup);
            }

            int next_lib = -1;
            double best_score = -1;
            for (auto lib_id:indices) {
                if (lib_score[lib_id] < 0) {
                    continue;
                }
                if (day + data.libraries[lib_id].signup >= data.D) {
                    continue;
                }

                if (lib_score[lib_id] > best_score) {
                    next_lib = lib_id;
                    best_score = lib_score[lib_id];
                }
            }

            if (next_lib != -1) {
                day_to_signup = data.libraries[next_lib].signup;
                solution.signups.push_back(next_lib);
                solution.books.emplace_back();
                data.libraries[next_lib].ready_day = day;
                lib_score[next_lib] = -1;
            }
        }
        day_to_signup--;

        for (int lib_index = 0; lib_index < solution.signups.size(); lib_index++) {
            auto &lib = data.libraries[solution.signups[lib_index]];
            if (lib.ready_day <= day) {
                int best_score = 0;
                int next_book = -1;
//#               pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(data, lib, best_score, next_book) if(NUM_THREADS>1)
                for (size_t i = 0; i < lib.books.size(); i++) {
                    int book_id = lib.books_v[i];
//                    if (data.scores[book_id] > best_score) {
//#                       pragma omp critical(max_element_set)
                    if (book_score[book_id] > best_score) {
                        best_score = book_score[book_id] *(1.0+
                                                           static_cast<double>(day))/ static_cast<double>(book_counter[book_id]);
                        next_book = book_id;
                    }
                }

                if (next_book >= 0) {
                    solution.books[lib_index].push_back(next_book);
                    book_score[next_book] = -100;
                }
            } else {
                break;
            }
        }
    }

    eval_solution(solution, inputs);
}
