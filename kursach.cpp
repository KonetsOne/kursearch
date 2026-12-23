#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

const int DATASETS = 1000;
const int QUERIES = 50;
const int MAX_VAL = 10000000;
const unsigned SEED = 12345;
const vector<int> SIZES = { 10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000 };

struct Result {
    int  pos;
    long probes;
    long cmps;
};

Result binary_search_count(const vector<int>& a, int key) {
    long probes = 0, cmps = 0;
    int left = 0, right = (int)a.size() - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        probes++;
        cmps++;
        if (a[mid] == key) return { mid, probes, cmps };
        cmps++;
        if (a[mid] < key) left = mid + 1;
        else              right = mid - 1;
    }
    return { -1, probes, cmps };
}

Result interpolation_search_count(const vector<int>& a, int key) {
    long probes = 0, cmps = 0;
    int left = 0, right = (int)a.size() - 1;
    while (left <= right) {

        cmps++;
        if (key < a[left]) break;
        cmps++;
        if (key > a[right]) break;

        int pos;
        if (a[left] == a[right]) pos = left;
        else
            pos = left + ((int64_t)(key - a[left]) * (right - left)
                / ((int64_t)a[right] - a[left]));

        probes++;
        cmps++;
        if (a[pos] == key) return { pos, probes, cmps };
        cmps++;
        if (a[pos] < key) left = pos + 1;
        else              right = pos - 1;
    }
    return { -1, probes, cmps };
}

enum class Dist { Uniform, Exponential, Sequential };

const vector<pair<Dist, string>> DISTS = {
    { Dist::Uniform,     "uniform" },
    { Dist::Exponential, "exponential" },
    { Dist::Sequential,  "sequential" },
};

int draw_value(Dist d, mt19937& gen) {
    switch (d) {
    case Dist::Uniform: {
        uniform_int_distribution<int> u(0, MAX_VAL);
        return u(gen);
    }
    case Dist::Exponential: {
        exponential_distribution<double> e(1.0 / 1e8);
        double x;
        do { x = e(gen); } while (x > MAX_VAL);
        return (int)x;
    }
    default: return 0;
    }
}

vector<int> make_array(Dist d, int n, mt19937& gen) {
    vector<int> a;
    if (d == Dist::Sequential) {
        const int step = 7;
        uniform_int_distribution<int> st(0, MAX_VAL - step * n);
        int start = st(gen);
        a.resize(n);
        for (int i = 0; i < n; i++) a[i] = start + step * i;
        return a;
    }
    while ((int)a.size() < n) {
        int need = n - (int)a.size();
        for (int i = 0; i < need; i++) a.push_back(draw_value(d, gen));
        sort(a.begin(), a.end());
        a.erase(unique(a.begin(), a.end()), a.end());
    }
    return a;
}

vector<int> hit_keys(const vector<int>& a, mt19937& gen) {
    uniform_int_distribution<int> idx(0, (int)a.size() - 1);
    vector<int> k(QUERIES);
    for (int& x : k) x = a[idx(gen)];
    return k;
}

vector<int> miss_keys(const vector<int>& a, mt19937& gen) {
    uniform_int_distribution<int> val(a.front(), a.back());
    vector<int> k;
    while ((int)k.size() < QUERIES) {
        int x = val(gen);
        if (!binary_search(a.begin(), a.end(), x)) k.push_back(x);
    }
    return k;
}

string num(double x) {
    ostringstream ss;
    ss << fixed << setprecision(3) << x;
    string s = ss.str();
    replace(s.begin(), s.end(), '.', ',');
    return s;
}

struct Acc {
    double bin_probes = 0, int_probes = 0, bin_cmps = 0, int_cmps = 0;
    long   int_max_probes = 0, int_max_cmps = 0;
};

int main() {
    mt19937 gen(SEED);
    ofstream out("results.csv");
    out << "distribution;size;mode;datasets;"
        "bin_probes;int_probes;bin_cmps;int_cmps;int_max_probes;int_max_cmps\n";

    for (const auto& dd : DISTS) {
        const Dist dist = dd.first;
        const string& dname = dd.second;
        for (int n : SIZES) {
            Acc acc[2];
            for (int ds = 0; ds < DATASETS; ds++) {
                vector<int> a = make_array(dist, n, gen);
                vector<int> keys[2] = { hit_keys(a, gen), miss_keys(a, gen) };

                for (int m = 0; m < 2; m++) {
                    Acc& c = acc[m];
                    for (int key : keys[m]) {
                        Result rb = binary_search_count(a, key);
                        Result ri = interpolation_search_count(a, key);

                        c.bin_probes += rb.probes; c.bin_cmps += rb.cmps;
                        c.int_probes += ri.probes; c.int_cmps += ri.cmps;
                        c.int_max_probes = max(c.int_max_probes, ri.probes);
                        c.int_max_cmps = max(c.int_max_cmps, ri.cmps);
                    }
                }
            }
            for (int m = 0; m < 2; m++) {
                Acc& c = acc[m];
                double q = (double)DATASETS * QUERIES;
                out << dname << ';' << n << ';' << (m == 0 ? "hit" : "miss") << ';' << DATASETS << ';'
                    << num(c.bin_probes / q) << ';' << num(c.int_probes / q) << ';'
                    << num(c.bin_cmps / q) << ';' << num(c.int_cmps / q) << ';'
                    << c.int_max_probes << ';' << c.int_max_cmps << '\n';
            }
            cout << dname << " n=" << n << " done\n";
        }
    }
    return 0;
}