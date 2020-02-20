#pragma once

inline int get_max_books(const Library &lib, int days_left) {
  days_left -= lib.signup;
  return max(0, min(lib.throughput * days_left, (int)lib.books.size()));
}

constexpr double min_score = -1e9;

inline double lib_score(const Library& lib, const vector<int>& sorted_books, const Inputs& input, int days_left,
    const unordered_set<int>& lib_ids, const unordered_set<int>& book_ids, std::vector<int> *out_book_ids = nullptr) {
  if (lib_ids.find(lib.id) != lib_ids.end()) {
    return min_score;
  }

  int max_books = get_max_books(lib, days_left);
  //cerr << max_books << " " << sorted_books.size() << " " << input.scores.size() << endl;

  double score = 0;
  int i = 0;
  int k = 0;
  while (i < max_books && k < sorted_books.size()) {
      int book_id = sorted_books[k];
      k++;
      if (book_ids.find(book_id) != book_ids.end()) {
          continue;
      }
      score += input.scores[book_id];
      i++;

      if (out_book_ids) {
          out_book_ids->push_back(book_id);
      }
  }
  return score / lib.signup;
}

void solve_core2duo(const Inputs &inputs, Solution &solution) {
  auto copy = inputs;

  vector<vector<int>> books;
  books.resize(inputs.libraries.size());

  unordered_set<int> lib_ids;
  unordered_set<int> book_ids;

  auto sort_pred = [&inputs](int lhs, int rhs) -> bool {
    return inputs.scores[lhs] > inputs.scores[rhs];
  };

  int days_left = inputs.D;

  auto max = [&days_left, &books, &inputs, &lib_ids, &book_ids](const Library& lhs, const Library& rhs) -> bool {
    return lib_score(lhs, books[lhs.id], inputs, days_left, lib_ids, book_ids) <
           lib_score(rhs, books[rhs.id], inputs, days_left, lib_ids, book_ids);
  };

  for (size_t i = 0; i < inputs.libraries.size(); i++) {
    auto& lib = inputs.libraries[i];
    std::copy(lib.books.begin(), lib.books.end(), std::back_inserter(books[i]));

    sort(books[i].begin(), books[i].end(), sort_pred);
  }
  cout << "sorted" << endl;

  vector<int> out_books = {};

  while (days_left > 0 && lib_ids.size() < inputs.libraries.size()) {
    //cout << "in" << endl;
    auto it = std::max_element(inputs.libraries.begin(), inputs.libraries.end(), max);

    if (it == inputs.libraries.end()) {
      // wtf
      cerr << "WTF IT IS NONE" << endl;
      return;
    }
    //cerr << "lib id size " << lib_ids.size() << endl;
    out_books.clear();
    double score = lib_score(*it, books[it->id], inputs, days_left, lib_ids, book_ids, &out_books);

    if (score < -1e8) {
      cerr << "ZERO SCORE" << endl;
      return;
    }

    //cout << "lib id " << it->id << endl;

    lib_ids.insert(it->id);
    solution.signups.emplace_back(it->id);

    int max_books = get_max_books(*it, days_left);
    max_books = min(max_books, (int)out_books.size());

    //cout << max_books << endl;

    std::vector<int> _books {};
    std::copy(out_books.begin(), out_books.begin() + max_books, std::back_inserter(_books));

    for (int id : out_books) {
        book_ids.insert(id);
    }

    solution.books.emplace_back(move(_books));

    days_left -= it->signup;
  }

}