#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <filesystem>
#include <algorithm>
#include <iomanip>
#include <stdexcept>

using namespace std;
namespace fs = std::filesystem;


// ============================================
// STRUCTURES
// ============================================

struct Item {
    int index;
    int weight;
    int profit;
};

struct Instance {
    string id;
    string family;
    int n;
    int capacity;
    vector<Item> items;
};

struct Result {
    long long value;
    vector<int> selected;
    long long states;
};

struct Verification {
    bool validCapacity;
    bool valueMatches;
    long long totalWeight;
    long long totalValue;
};


// ============================================
// 1. TOP-DOWN - MEMOIZATION
// ============================================

Result knapsackTopDown(
    const vector<Item>& items,
    int capacity
) {
    int n = items.size();

    vector<vector<long long>> memo(
        n + 1,
        vector<long long>(capacity + 1, -1)
    );

    long long states = 0;

    function<long long(int, int)> solve =
        [&](int i, int remaining) -> long long {

        if (i == n)
            return 0;

        if (memo[i][remaining] != -1)
            return memo[i][remaining];

        states++;

        // Option 1: Do not select the item
        long long without = solve(i + 1, remaining);

        // Option 2: Select the item
        long long with = 0;

        if (items[i].weight <= remaining) {
            with = items[i].profit +
                   solve(i + 1, remaining - items[i].weight);
        }

        memo[i][remaining] = max(without, with);

        return memo[i][remaining];
    };

    long long maximumValue = solve(0, capacity);

    // Reconstruct selected items

    vector<int> selected;
    int remaining = capacity;

    for (int i = 0; i < n; i++) {

        if (solve(i, remaining) >
            solve(i + 1, remaining)) {

            selected.push_back(items[i].index);
            remaining -= items[i].weight;
        }
    }

    return {
        maximumValue,
        selected,
        states
    };
}


// ============================================
// 2. BOTTOM-UP - TABULATION
// ============================================

Result knapsackBottomUp(
    const vector<Item>& items,
    int capacity
) {
    int n = items.size();

    vector<long long> dp(capacity + 1, 0);

    // Store decisions for reconstruction
    vector<vector<bool>> decisions(
        n,
        vector<bool>(capacity + 1, false)
    );

    for (int i = 0; i < n; i++) {

        int weight = items[i].weight;
        int profit = items[i].profit;

        // Descending capacity prevents selecting an item twice
        for (int c = capacity; c >= weight; c--) {

            long long candidate =
                profit + dp[c - weight];

            if (candidate > dp[c]) {

                dp[c] = candidate;
                decisions[i][c] = true;
            }
        }
    }

    long long maximumValue = dp[capacity];

    // Reconstruct selected items

    vector<int> selected;
    int remaining = capacity;

    for (int i = n - 1; i >= 0; i--) {

        if (decisions[i][remaining]) {

            selected.push_back(items[i].index);

            remaining -= items[i].weight;
        }
    }

    reverse(selected.begin(), selected.end());

    return {
        maximumValue,
        selected,
        0
    };
}


// ============================================
// 3. SOLUTION VERIFICATION
// ============================================

Verification verifySolution(
    const vector<Item>& items,
    int capacity,
    const vector<int>& selected,
    long long reportedValue
) {
    long long totalWeight = 0;
    long long totalValue = 0;

    for (const Item& item : items) {

        if (find(
            selected.begin(),
            selected.end(),
            item.index
        ) != selected.end()) {

            totalWeight += item.weight;
            totalValue += item.profit;
        }
    }

    return {
        totalWeight <= capacity,
        totalValue == reportedValue,
        totalWeight,
        totalValue
    };
}


// ============================================
// 4. CSV READING
// ============================================

// Handles ordinary CSV fields and quoted fields.

vector<string> splitCSV(const string& line) {

    vector<string> fields;
    string field;
    bool insideQuotes = false;

    for (size_t i = 0; i < line.size(); i++) {

        char ch = line[i];

        if (ch == '"') {

            if (insideQuotes &&
                i + 1 < line.size() &&
                line[i + 1] == '"') {

                field += '"';
                i++;
            }
            else {
                insideQuotes = !insideQuotes;
            }
        }
        else if (ch == ',' && !insideQuotes) {

            fields.push_back(field);
            field.clear();
        }
        else {
            field += ch;
        }
    }

    fields.push_back(field);

    return fields;
}


unordered_map<string, int> getHeaders(
    const vector<string>& headers
) {
    unordered_map<string, int> positions;

    for (int i = 0; i < (int)headers.size(); i++) {
        positions[headers[i]] = i;
    }

    return positions;
}


// ============================================
// 5. LOAD ALL DATASET INSTANCES
// ============================================

vector<Instance> loadAllInstances(
    const fs::path& datasetRoot
) {
    vector<Instance> instances;

    vector<fs::path> folders;

    for (const auto& entry :
         fs::directory_iterator(datasetRoot)) {

        if (entry.is_directory() &&
            entry.path().filename().string().find("knapsack_n") == 0) {

            folders.push_back(entry.path());
        }
    }

    sort(folders.begin(), folders.end());

    if (folders.empty()) {
        throw runtime_error("No dataset folders found.");
    }

    for (const auto& folder : folders) {

        string folderName = folder.filename().string();

        string number = folderName.substr(10);

        int n = stoi(number);

        fs::path instancesFile =
            folder / ("instances_n" + number + ".csv");

        fs::path itemsFile =
            folder / ("items_n" + number + ".csv");

        if (!fs::exists(instancesFile) ||
            !fs::exists(itemsFile)) {

            cout << "Skipping " << folderName << endl;
            continue;
        }

        ifstream instanceInput(instancesFile);
        ifstream itemInput(itemsFile);

        string line;

        if (!getline(instanceInput, line))
            continue;

        auto instanceHeaders = getHeaders(splitCSV(line));

        if (!getline(itemInput, line))
            continue;

        auto itemHeaders = getHeaders(splitCSV(line));

        unordered_map<string, vector<Item>> groupedItems;

        // Read items

        while (getline(itemInput, line)) {

            auto row = splitCSV(line);

            string id = row[itemHeaders.at("instance_id")];

            Item item;

            item.index =
                stoi(row[itemHeaders.at("item_index")]);

            item.weight =
                stoi(row[itemHeaders.at("weight")]);

            item.profit =
                stoi(row[itemHeaders.at("profit")]);

            if (item.weight < 0 || item.profit < 0)
                throw runtime_error("Negative weight or profit.");

            groupedItems[id].push_back(item);
        }

        // Read instances

        while (getline(instanceInput, line)) {

            auto row = splitCSV(line);

            Instance instance;

            instance.id =
                row[instanceHeaders.at("instance_id")];

            instance.family =
                row[instanceHeaders.at("family")];

            instance.n =
                stoi(row[instanceHeaders.at("n")]);

            instance.capacity =
                stoi(row[instanceHeaders.at("capacity")]);

            if (instance.capacity < 0)
                throw runtime_error("Negative capacity.");

            instance.items = groupedItems[instance.id];

            sort(
                instance.items.begin(),
                instance.items.end(),
                [](const Item& a, const Item& b) {
                    return a.index < b.index;
                }
            );

            if ((int)instance.items.size() != instance.n) {

                throw runtime_error(
                    "Incorrect item count: " + instance.id
                );
            }

            instances.push_back(instance);
        }
    }

    if (instances.empty())
        throw runtime_error("No instances were loaded.");

    return instances;
}


// ============================================
// 6. EXECUTION TIME MEASUREMENT
// ============================================

template <typename Function>
double measureTime(Function function) {

    auto start = chrono::steady_clock::now();

    function();

    auto end = chrono::steady_clock::now();

    chrono::duration<double> elapsed = end - start;

    return elapsed.count();
}


// ============================================
// 7. MAIN
// ============================================

int main() {

    try {

        // Locate dataset folder

        fs::path datasetRoot = fs::current_path();

        if (!fs::exists(datasetRoot / "knapsack_n0020")) {

            if (fs::exists(
                datasetRoot / "knapsack_dataset_students" /
                "knapsack_n0020"
            )) {

                datasetRoot /= "knapsack_dataset_students";
            }
            else {
                throw runtime_error(
                    "Dataset folders not found. "
                    "Check your folder structure."
                );
            }
        }

        vector<Instance> instances =
            loadAllInstances(datasetRoot);

        cout << "TASK 2 - KNAPSACK DYNAMIC PROGRAMMING\n";
        cout << "========================================\n";

        cout << "Instances loaded: "
             << instances.size() << "\n\n";

        // Create results CSV

        ofstream output(datasetRoot / "Task2_results.csv");

        output
            << "instance_id,family,n,capacity,"
            << "top_down_value,bottom_up_value,"
            << "top_down_time,bottom_up_time,"
            << "top_down_memory_estimate,bottom_up_memory_estimate,"
            << "top_down_states,"
            << "same_value,verification\n";

        int passed = 0;

        // Process every instance

        for (int k = 0; k < (int)instances.size(); k++) {

            const Instance& instance = instances[k];

            const auto& items = instance.items;

            int capacity = instance.capacity;
            int n = instance.n;

            cout << "[" << k + 1 << "/"
                 << instances.size() << "] "
                 << instance.id << "\n";

            Result topResult;
            Result bottomResult;

            // Top-Down execution time

            double topTime = measureTime([&]() {

                topResult =
                    knapsackTopDown(items, capacity);

            });

            // Bottom-Up execution time

            double bottomTime = measureTime([&]() {

                bottomResult =
                    knapsackBottomUp(items, capacity);

            });

            // Verification

            Verification topCheck = verifySolution(
                items,
                capacity,
                topResult.selected,
                topResult.value
            );

            Verification bottomCheck = verifySolution(
                items,
                capacity,
                bottomResult.selected,
                bottomResult.value
            );

            bool sameValue =
                topResult.value == bottomResult.value;

            bool valid =
                topCheck.validCapacity &&
                topCheck.valueMatches &&
                bottomCheck.validCapacity &&
                bottomCheck.valueMatches &&
                sameValue;

            if (valid)
                passed++;

            // Estimated DP storage in bytes.
            // These are estimates, not measured peak RAM.

            long long topMemory =
                (long long)(n + 1) *
                (capacity + 1) *
                sizeof(long long);

            long long bottomMemory =
                (long long)(capacity + 1) *
                sizeof(long long) +
                (long long)n *
                (capacity + 1) *
                sizeof(bool);

            // Display results

            cout << "Top-Down value: "
                 << topResult.value << "\n";

            cout << "Bottom-Up value: "
                 << bottomResult.value << "\n";

            cout << "Same optimal value: "
                 << (sameValue ? "True" : "False") << "\n";

            cout << "Verification: "
                 << (valid ? "PASS" : "FAIL") << "\n\n";

            // Export results

            output
                << instance.id << ","
                << instance.family << ","
                << n << ","
                << capacity << ","
                << topResult.value << ","
                << bottomResult.value << ","
                << fixed << setprecision(9)
                << topTime << ","
                << bottomTime << ","
                << topMemory << ","
                << bottomMemory << ","
                << topResult.states << ","
                << (sameValue ? "True" : "False") << ","
                << (valid ? "PASS" : "FAIL")
                << "\n";
        }

        output.close();

        // Final summary

        cout << "========================================\n";
        cout << "FINAL SUMMARY\n";
        cout << "========================================\n";

        cout << "Instances processed: "
             << instances.size() << "\n";

        cout << "Successful instances: "
             << passed << "\n";

        cout << "Failed instances: "
             << instances.size() - passed << "\n";

        cout << "\nResults saved in Task2_results.csv\n";
    }

    catch (const exception& e) {

        cerr << "\nERROR: " << e.what() << endl;

        return 1;
    }

    return 0;
}
