#pragma once

#include <algorithm>
#include <iostream>
#include <numeric>      // std::iota
#include <vector>
#include <set>

void PrintKuddai(const Solution& solution) {
  std::cout << "start " << solution.signups.size()  << std::endl;
  for (int i = 0; i < solution.signups.size(); ++i) {
    std::cout << "library " << solution.signups[i] << " books ";
    for (int j = 0; j < solution.books[i].size(); ++j) {
      std::cout << solution.books[i][j] << " ";
    }
    std::cout <<std::endl;
  }
  std::cout << "finish" << std::endl;
}

void SolveKuddai(Inputs input, Solution& solution) {
  solution.reset();
  auto& lv = input.libraries;
  std::vector<std::size_t> li(lv.size());
  std::iota(li.begin(), li.end(), 0);
  std::sort(li.begin(), li.end(), [&](size_t i1, size_t i2) {
    return lv[i1].signup < lv[i2].signup;
  });
  
  int d = 0;
  std::set<int> ubooks;
  solution.score = 0;
  for (int i : li) {
    auto& l = lv[i];
    std::vector<int> ibs(l.books.begin(), l.books.end());
    std::sort(ibs.begin(), ibs.end(), [&](int i1, int i2) {
      return input.scores[i1] > input.scores[i2];
    });

    int j = 0;
    bool first = true;
    while (j < ibs.size() && d < input.D) {
      int t = (j == 0) ? l.signup + 1 : 1;
      if (d + t > input.D) {
        break;
      }
      for (int w = 0; w < l.throughput && j < ibs.size(); ++j) {
        int k = ibs[j];
        if (ubooks.find(k) != ubooks.end()) {
          continue;
        }
        // solution.score += input.scores[k];
        if (first) {
          // std::cout << "kuddai " << i << " k " << k << " s " << input.scores[k] << " d " << d << std::endl;
          d += t;
          // solution.score += input.scores[k];
          solution.signups.push_back(i);
          solution.books.emplace_back();
          first = false;
        }
        solution.books.back().push_back(k);
        ubooks.insert(k);
        ++w; 
      }
    }

    if (d > input.D) {
      break;
    }
  }
  // PrintKuddai(solution);
  eval_solution(solution, input);
}
