#pragma once

inline int get_max_books(const Library &lib, int days_left) {
  days_left -= lib.signup;
  return max(0, min(lib.throughput * days_left, (int)lib.books.size()));
}

inline size_t lib_score(const Library& lib, const vector<int>& sorted_books, const Inputs& input, int days_left, const unordered_set<int>& lib_ids) {
  if (lib_ids.find(lib.id) != lib_ids.end()) {
    return 0;
  }

  int max_books = get_max_books(lib, days_left);

  size_t score = 0;
  for (size_t i = 0; i < max_books; i++) {
    int book_id = sorted_books[i];
    score += input.scores[book_id];
  }
  return score;
}

void solve_core2duo(const Inputs &inputs, Solution &solution) {
  auto copy = inputs;

  vector<vector<int>> books;
  books.resize(inputs.libraries.size());

  unordered_set<int> lib_ids;

  auto sort_pred = [&inputs](int lhs, int rhs) -> bool {
    return inputs.scores[lhs] > inputs.scores[rhs];
  };

  int days_left = inputs.D;

  auto max = [&days_left, &books, &inputs, &lib_ids](const Library& lhs, const Library& rhs) -> bool {
    return lib_score(lhs, books[lhs.id], inputs, days_left, lib_ids) < lib_score(rhs, books[lhs.id], inputs, days_left, lib_ids);
  };

  for (size_t i = 0; i < inputs.libraries.size(); i++) {
    auto& lib = inputs.libraries[i];
    std::copy(lib.books.begin(), lib.books.end(), std::back_inserter(books[i]));

    sort(books[i].begin(), books[i].end(), sort_pred);
  }
  cout << "sorted" << endl;

  while (days_left > 0 && lib_ids.size() < inputs.libraries.size()) {
    //cout << "in" << endl;
    auto it = std::max_element(inputs.libraries.begin(), inputs.libraries.end(), max);

    if (it == inputs.libraries.end()) {
      // wtf
      cerr << "WTF IT IS NONE" << endl;
      return;
    }
    //cerr << "lib id size " << lib_ids.size() << endl;

    if (lib_score(*it, books[it->id], inputs, days_left, lib_ids) == 0) {
      cerr << "ZERO SCORE" << endl;
      return;
    }

    //cout << "lib id " << it->id << endl;

    lib_ids.insert(it->id);
    solution.signups.emplace_back(it->id);

    int max_books = get_max_books(*it, days_left);

    //cout << max_books << endl;

    std::vector<int> _books {};
    std::copy(books[it->id].begin(), books[it->id].begin() + max_books, std::back_inserter(_books));

    solution.books.emplace_back(move(_books));

    days_left -= it->signup;
  }

}