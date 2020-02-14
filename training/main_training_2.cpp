#include <omp.h>
#include <cstdio>
#include <vector>
#include <cmath>
#include <set>
#include <map>
#include <memory>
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

struct Point {
    int x_, y_;

    Point(int x, int y) : x_(x), y_(y) {}
    Point() : x_(0), y_(0) {}

    int distance(const Point to) const {
	return (int) ceil(sqrt((to.x_ - x_) * (to.x_ - x_) + (to.y_ - y_) * (to.y_ - y_)));
    }
};

struct Drone;
struct Warehouse;
struct Order;

struct Inputs {
    std::vector<Drone> drones;
    int turns{};
    int max_payload{};

    std::vector<int> stock;  // map[product_id] => weight
    std::vector<Warehouse> warehouses;
    std::vector<Order> orders;

    void update_turns() {
        int next_turns = turns;
        for (const auto &drone : drones) {
        }
    }
};

typedef std::unordered_map<size_t, int> Pack;  // map[product_id] => quantity
// quantity cannot be 0

struct Warehouse {
    int id;
    Point position;
    Pack availability;
};

struct Drone {
    int id;
    Point position;
    int elapsed = 0;
    Pack inventory;

    bool empty() {
        return inventory.empty();
    }

    void reset() {
        elapsed = 0;
    }

    int evaluate(Point to) const {
        return position.distance(to);
    }

    int move(Point to) {
        int d = evaluate(to);
        elapsed += d;
	this->position = to;
        return d;
    }
};

struct Order {
    int id;
    Point position;
    Pack items;
};

struct Command {
    size_t drone_id;

    virtual void serialize(std::ostream &out) = 0;

    virtual int evaluate(Inputs world) = 0;

    virtual long long execute(Inputs &world) = 0;
};

class parse_error : public std::exception {
public:
    parse_error(const char *msg) : msg_(msg) {}

    parse_error(const std::string &msg) : msg_(msg) {}

    const char *what() const throw() {
        return msg_.c_str();
    }

protected:
    std::string msg_;
};

struct Load : Command {
    static const char C = 'L';

    size_t product_id;
    size_t warehouse_id;
    int quantity;

    void serialize(std::ostream &out) {
        out << drone_id << ' ' << C << ' ' << warehouse_id << ' ' << product_id << ' ' << quantity << endl;
    }

    int evaluate(Inputs world) {
        const auto drone = world.drones[drone_id];
        const auto warehouse = world.warehouses[warehouse_id];

        return
                drone.elapsed +
                drone.evaluate(warehouse.position) +
                1;
    }

    long long execute(Inputs &world) {
        auto &drone = world.drones[drone_id];
        auto &warehouse = world.warehouses[warehouse_id];

        drone.elapsed += drone.move(warehouse.position);
        drone.elapsed += 1;

        int leftover = warehouse.availability[product_id];
        leftover -= quantity;

        assert(((void) "leftover is non-negative", leftover >= 0));

        if (leftover == 0) {
            warehouse.availability.erase(product_id);
        }

        drone.inventory[product_id] += quantity;

        return 0;
    }
};

struct Unload : Load {
    static const char C = 'U';

    void serialize(std::ostream &out) {
        out << drone_id << ' ' << C << ' ' << warehouse_id << ' ' << product_id << ' ' << quantity << endl;
    }

    int evaluate(Inputs world) {
        const auto drone = world.drones[drone_id];
        const auto warehouse = world.warehouses[warehouse_id];

        return
                drone.elapsed +
                drone.evaluate(warehouse.position) +
                1;
    }

    long long execute(Inputs &world) {
        auto &drone = world.drones[drone_id];
        auto &warehouse = world.warehouses[warehouse_id];

        drone.elapsed += drone.move(warehouse.position);
        drone.elapsed += 1;

        int leftover = drone.inventory[product_id];
        leftover -= quantity;

        assert(((void) "leftover is non-negative", leftover >= 0));

        if (leftover == 0) {
            drone.inventory.erase(product_id);
        }

        warehouse.availability[product_id] += quantity;

        return 0;
    }
};

struct Deliver : Command {
    size_t order_id;
    size_t product_id;
    int quantity;

    static const char C = 'D';

    void serialize(std::ostream &out) {
        out << drone_id << ' ' << C << ' ' << order_id << ' ' << product_id << ' ' << quantity << endl;
    }

    int evaluate(Inputs world) {
        const auto drone = world.drones[drone_id];
        const auto order = world.orders[order_id];

        return
                drone.elapsed +
                drone.evaluate(order.position) +
                1;
    }

    long long execute(Inputs &world) {
        auto &drone = world.drones[drone_id];
        auto &order = world.orders[order_id];

        drone.elapsed += drone.move(order.position);
        drone.elapsed += 1;

        assert(((void) "order does not require this type ", order.items.count(product_id) > 0));
        order.items[product_id] -= quantity;
        assert(((void) "too much given to order", order.items[product_id] >= 0));

        if(!order.items[product_id]){
            order.items.erase(product_id);
        }

        int leftover = drone.inventory[product_id];
        leftover -= quantity;

        assert(((void) "leftover is non-negative", leftover >= 0));

        if (leftover == 0) {
            drone.inventory.erase(product_id);
        }

        if (drone.elapsed < world.turns) {
            if(order.items.empty()) {
                return ceil(100.0 * ((double) (world.turns - drone.elapsed) / world.turns));
            }
        }

        return 0;
    }
};

struct Wait : Command {
    int time;

    static const char C = 'W';

    void serialize(std::ostream &out) {
        out << drone_id << ' ' << C << ' ' << time << endl;
    }

    int evaluate(Inputs world) {
        const auto drone = world.drones[drone_id];
        return time;
    }

    long long execute(Inputs &world) {
        auto &drone = world.drones[drone_id];
        drone.elapsed += time;
        return 0;
    }
};

shared_ptr<Command> deserialize(std::istream &in) {
    char c;
    int drone_id;

    in >> drone_id;
    in >> c;

    switch (c) {
        case Load::C: {
            auto result = make_shared<Load>();
	    result->drone_id = drone_id;
            in >> result->warehouse_id;
            in >> result->product_id;
            in >> result->quantity;
            return result;
        }

        case Unload::C: {
            auto result = make_shared<Unload>();
	    result->drone_id = drone_id;
            in >> result->warehouse_id;
            in >> result->product_id;
            in >> result->quantity;
            return result;
        }

        case Deliver::C: {
            auto result = make_shared<Deliver>();
	    result->drone_id = drone_id;
            in >> result->order_id;
            in >> result->product_id;
            in >> result->quantity;
            return result;
        }

        case Wait::C: {
            auto result = make_shared<Wait>();
	    result->drone_id = drone_id;
            in >> result->time;
            return result;
        }
    }

    throw parse_error("cannot parse command");
    return nullptr;
}

struct Solution {
    long long score = -1e10;

    std::vector<shared_ptr<Command>> commands;

    void reset() {
        score = 0;
        commands.clear();
    }
};

/******************** EVAL/SOLVE ********************/

void eval_solution(const Inputs &input, Solution &sol) {
    auto world = input;
    long long score = 0;

  unordered_map<int, int> drone_ticks {};
  unordered_set<int> fulfilled {};

  for (size_t i = 0; i < input.drones.size(); i++) {
    drone_ticks.insert(make_pair<int, int>(i, 0));
  }

  for (const auto& command : sol.commands) {
    int ticks_elapsed = command->evaluate(world) - world.drones[command->drone_id].elapsed;
   // command->serialize(cout);
    //cout << ticks_elapsed << endl;
    drone_ticks[command->drone_id] += ticks_elapsed;

    command->execute(world);
    if (dynamic_cast<Deliver*>(command.get())) {
      for (size_t i = 0; i < world.orders.size(); i++) {
        auto& order = world.orders[i];
        size_t order_sum = 0;

        for (const auto& pair : order.items) {
          order_sum += pair.second;
        }

        if (order_sum == 0 && fulfilled.count(i) == 0) {
          // Fulfilled
          int ful_tick = drone_ticks[command->drone_id] - 1;
          //cerr << "done " << i << " at " << ful_tick << endl;
          fulfilled.insert(i);
          score += ceil((input.turns - ful_tick) / static_cast<float>(input.turns) * 100);
        }
      }
    }
  }
  //cerr << "S"<<score << endl;
  sol.score = score;
}

void solve_mort(Inputs world, Solution &solution) {
    solution.reset();

    while (true) {
        shared_ptr<Drone> earliest_drone = nullptr;
        int time = world.turns * 2;
        for (auto &drone: world.drones) {
            if (drone.elapsed < time) {
                time = drone.elapsed;
                earliest_drone = make_shared<Drone>(drone);
            }
        }
        if (time >= world.turns) {
            break;
        }

//        shared_ptr<Command> c = nullptr;
        bool stop = true;
        for (auto &order:world.orders) {
            if(order.items.empty()){
                continue;
            }
            for (auto it = order.items.begin(); it != order.items.end(); ++it) {
                stop = false;
                long long min_score = 9999999999;
                int closest_wh_id = -1;
                int items_count = -1;
#               pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(min_score, closest_wh_id, items_count, it, earliest_drone, world) if(NUM_THREADS>1)
                forn(wh_id, world.warehouses.size()) {
                    auto item = world.warehouses[wh_id].availability.find(it->first);
                    if (item != world.warehouses[wh_id].availability.end()) {
                        long long score = earliest_drone->position.distance(world.warehouses[wh_id].position);
                        if (score < min_score) {
#                           pragma omp critical(find_closest_order)
                            if (score < min_score) {
                                min_score = score;
                                closest_wh_id = wh_id;
                                items_count = item->second;
                            }
                        }
                    }
                }

                Load l;
                l.warehouse_id = closest_wh_id;
                l.drone_id = earliest_drone->id;
                l.quantity = min(items_count, it->second);
                l.product_id = it->first;

                Deliver d;
                d.product_id = it->first;
                d.drone_id = earliest_drone->id;
                d.quantity = min(items_count, it->second);
                d.order_id = order.id;

                solution.score += l.execute(world);
                solution.score += d.execute(world);
                solution.commands.push_back(make_shared<Load>(l));
                solution.commands.push_back(make_shared<Deliver>(d));
                break;
            }
            break;
        }

        if(stop){
            break;
        }

//        if (!earliest_drone->empty()) {
//            long long min_score = 9999999999;
//#           pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(min_score, earliest_drone, c, world) if(NUM_THREADS>1)
//            forn(order_i, world.orders.size()) {
//                long long score = 9999999999;
//                shared_ptr<Deliver> dc = nullptr;
//                auto order = world.orders[order_i];
//                for (auto it = earliest_drone->inventory.begin(); it != earliest_drone->inventory.end(); ++it) {
//                    auto item = order.items.find(it->first);
//                    if (item != order.items.end()) {
//                        score = order.position.distance(earliest_drone->position);
//                        dc->drone_id = earliest_drone->id;
//                        dc->order_id = order.id;
//                        dc->product_id = item->first;
//                        dc->quantity = min(item->second, it->second);
//                        break;
//                    }
//                }
//
//                if (score < min_score) {
//#                   pragma omp critical(find_closest_order)
//                    if (score < min_score) {
//                        min_score = score;
//                        c = dc;
//                    }
//                }
//            }
//
//            if (!c) {
//                // TODO: if there is no one with exist items - СТРАДАТ - unload to closest warehouse.
//            }
//
//        } else {
//            // take first required item in orders.
//            int required_item =
//            c = make_shared<Load>();
//        }

//        c = make_shared<Wait>();
//        dynamic_cast<Wait *>(c.get())->time = 1;
//
//        solution.score += c->execute(world);
//        solution.commands.push_back(c);
    }
}


void solve(const Inputs &inputs, Solution &solution) {
    solution.reset();

    /** EXAMPLE: find next element with max score for greedy algorithm **/
    double max_score = 0.0;
    size_t max_score_element = -1;

#   pragma omp parallel for num_threads(NUM_THREADS) default(none) shared(inputs, max_score, max_score_element) if(NUM_THREADS>1)
    forn(i, 0) {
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

    eval_solution(inputs, solution);
}

/******************** IO ********************/

void read_input(Inputs &inputs, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        cerr << "File " << filename << " not found" << endl;
        exit(1);
    }

    int w, h /* Size of world */;
    int nd; /* Number of drones, number of turns, max payload */;
    fin >> w >> h >> nd >> inputs.turns >> inputs.max_payload;
    inputs.drones.resize(nd);
    forn(i, nd) {
        inputs.drones[i].id = i;
    }

    int np; /* Number of product types */
    fin >> np;
    inputs.stock.resize(np);
    forn(i, np) {
        fin >> inputs.stock[i];
    }

    int nw; /* Number of warehouses */
    fin >> nw;
    inputs.warehouses.resize(nw);
    forn(i, nw) {
        fin >> inputs.warehouses[i].position.x_;
        fin >> inputs.warehouses[i].position.y_;
        inputs.warehouses[i].id = i;

        forn(j, np) {
            int n; /* Availability of product j of warehouse i */
            fin >> n;
            inputs.warehouses[i].availability[j] += n;
        }
    }

    int no; /* Number of orders */
    fin >> no;
    inputs.orders.resize(no);
    forn(i, no) {
        fin >> inputs.orders[i].position.x_;
        fin >> inputs.orders[i].position.y_;
        inputs.orders[i].id = i;
        int ni; /* Number of items in order i */
        fin >> ni;
        forn(j, ni) {
            int t;
            fin >> t;
            inputs.orders[i].items[t] += 1;
        }
    }

    // TODO: print statistics to cerr
    fin.close();
}

void export_input(Inputs inputs, const string &filename) {
    ofstream fout(filename);

    fout << "{\"stock\": [";
    forn(i, inputs.stock.size()) {
        if (i > 0) {
            fout << ", ";
        }
        fout << inputs.stock[i];
    }

    fout << "], \"warehouses\": [";
    forn(i, inputs.warehouses.size()) {
        if (i > 0) {
            fout << ", ";
        }
        fout << "{\"x\": " << inputs.warehouses[i].position.x_;
        fout << ", \"y\": " << inputs.warehouses[i].position.y_;
        fout << ", \"availability\": [";
        bool j = false;
        for (auto it : inputs.warehouses[i].availability) {
            if (j) {
                fout << ", ";
            }
            fout << "{\"item_id\": " << it.first;
            fout << ", \"quantity\": " << it.second;
            fout << "}";
            j = true;
        }
        fout << "]}";
    }

    fout << "], \"orders\": [";
    forn(i, inputs.orders.size()) {
        if (i > 0) {
            fout << ", ";
        }
        fout << "{\"x\": " << inputs.orders[i].position.x_;
        fout << ", \"y\": " << inputs.orders[i].position.y_;
        fout << ", \"items\": [";
        bool j = false;
        for (auto it : inputs.orders[i].items) {
            if (j) {
                fout << ", ";
            }
            fout << "{\"id\": " << it.first;
            fout << ", \"quantity\": " << it.second;
            fout << "}";
            j = true;
        }
        fout << "]}";
    }
    fout << "]}";

    fout.close();
}

void save_solution(const Solution &sol, const string &filename) {
    ofstream fout(filename);

    fout << sol.commands.size() << endl;
    for (auto c : sol.commands) {
        c->serialize(fout);
    }
    fout.close();
}

bool read_solution(Solution &solution, const string &filename) {
    ifstream fin(filename);
    if (!fin) {
        return false;
    }

    int n;
    fin >> n;

    forn(i, n) {
        auto cmd = deserialize(fin);
        solution.commands.push_back(cmd);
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

    export_input(inputs, replace_ext(input_name, "in.json"));

    Solution current;
    Solution best;
    cerr << "LOADING PREV SOLUTION...";
    if (read_solution(best, ans_name)) {
        eval_solution(inputs, best);
        cerr << " OK score:  " << best.score << endl;
    } else {
        cerr << " FAILED - doesn't exist" << endl;
    }

    cerr << endl << "SOLVING..." << endl;
    const int max_repeats = 10;
    forn(i, max_repeats) {
        auto t0 = Time::now();
        solve_mort(inputs, current);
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
