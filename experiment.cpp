#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <iomanip> // setw in visualizeCollisions

using namespace std;

uint32_t HashCodePrimary(const string &str) {
    uint32_t h = 0;
    for (char ch : str) {
        h = h * 31u + static_cast<unsigned char>(ch);
    }
    return h;
}

uint32_t HashCodeSecondary(const string &str) {
    uint32_t h = 5381u;
    for (char ch : str) {
        h = ((h << 5) + h) + static_cast<unsigned char>(ch); // hash * 33 + ch
    }
    return h;
}

struct Node {
    string word;
    int occurrences;
    int totalSteps;

    Node(const string& w, int steps) : word(w), occurrences(1), totalSteps(steps) {}
};

class LinkedList {
public:
    vector<unique_ptr<Node>> nodes;

    Node* findOrInsert(const string& word, int& steps, bool& inserted) {
        for (auto& node : nodes) {
            steps++;
            if (node->word == word) {
                node->occurrences++;
                node->totalSteps += steps;
                inserted = false;
                return node.get();
            }
        }
        nodes.emplace_back(make_unique<Node>(word, steps + 1));
        inserted = true;
        return nodes.back().get();
    }

    vector<Node> collectWords() const {
        vector<Node> collectedWords;
        for (const auto& node : nodes) {
            collectedWords.push_back(*node);
        }
        return collectedWords;
    }
};

class HashTable {
private:
    vector<LinkedList> table;
    vector<int> collisionCounts;
    size_t tableSize;
    size_t numElements;
    double maxLoadFactor;
    bool useSecondaryHash;

public:
    explicit HashTable(size_t size, double loadFactorThreshold = 0.75, bool secondaryHash = false)
        : table(size > 0 ? size : 1),
          collisionCounts(size > 0 ? size : 1, 0),
          tableSize(size > 0 ? size : 1),
          numElements(0),
          maxLoadFactor(loadFactorThreshold),
          useSecondaryHash(secondaryHash) {}

    size_t getHashIndex(const string& word) const {
        uint32_t hashValue = useSecondaryHash ? HashCodeSecondary(word) : HashCodePrimary(word);
        return static_cast<size_t>(hashValue) % tableSize;
    }

    size_t bucketCount() const { return tableSize; }
    size_t size() const { return numElements; }

    void insert(const string& word) {
        size_t index = getHashIndex(word);
        bool hadExistingNodes = !table[index].nodes.empty();
        int steps = 0;
        bool inserted = false;

        table[index].findOrInsert(word, steps, inserted);
        if (inserted) {
            numElements++;
            if (hadExistingNodes) {
                collisionCounts[index]++;
            }
            if (static_cast<double>(numElements) / static_cast<double>(tableSize) > maxLoadFactor) {
                rehash();
            }
        }
    }

    void rehash() {
        size_t newSize = tableSize * 2;
        tableSize = newSize;
        vector<LinkedList> newTable(newSize);
        vector<int> newCollisionCounts(newSize, 0);

        for (auto& list : table) {
            for (auto& node : list.nodes) {
                size_t index = getHashIndex(node->word);
                if (!newTable[index].nodes.empty()) {
                    newCollisionCounts[index]++;
                }
                newTable[index].nodes.push_back(move(node));
            }
        }

        table = move(newTable);
        collisionCounts = move(newCollisionCounts);
    }

    void visualizeCollisions() const {
        cout << "\nCollision Distribution Across Buckets:\n";
        for (size_t i = 0; i < tableSize; ++i) {
            cout << "Bucket " << setw(4) << i << ": " << setw(2) << collisionCounts[i] << " collisions\n";
        }
    }

    vector<vector<Node>> collectAllWords() const {
        vector<vector<Node>> wordStatsBySlot;
        for (const auto& list : table) {
            wordStatsBySlot.push_back(list.collectWords());
        }
        return wordStatsBySlot;
    }
};

class WordCounter {
private:
    vector<int> tableSizes = {500, 1000, 2000, 5000, 10000};
    const string filename = "LittleWomen.txt";

public:
    void processFile() {
        for (int size : tableSizes) {
            HashTable hashTable(static_cast<size_t>(size));
            ifstream file(filename);

            if (!file.is_open()) {
                throw runtime_error("Error: Could not open the file " + filename);
            }

            string word;
            while (file >> word) {
                hashTable.insert(word);
            }
            file.close();

            vector<vector<Node>> wordStatsBySlot = hashTable.collectAllWords();

            writeCSV(size, wordStatsBySlot);
            cout << "Hash table of size " << size << " (final buckets: " << hashTable.bucketCount() << ") processed and saved to CSV.\n";

            hashTable.visualizeCollisions();
        }
    }

    static string escapeCSVField(const string& field) {
        if (field.find_first_of(",\"\r\n") == string::npos) {
            return field;
        }
        string escaped;
        escaped.reserve(field.size() + 2);
        escaped.push_back('"');
        for (char ch : field) {
            if (ch == '"') {
                escaped.push_back('"');
            }
            escaped.push_back(ch);
        }
        escaped.push_back('"');
        return escaped;
    }

    void writeCSV(int tableSize, const vector<vector<Node>>& wordStatsBySlot) {
        string csvFilename = "WordStats_TableSize_" + to_string(tableSize) + ".csv";
        ofstream outFile(csvFilename);
        if (!outFile.is_open()) {
            throw runtime_error("Error: Could not open output CSV file " + csvFilename);
        }

        outFile << "Word,Occurrences,Steps\n";

        for (const auto& slot : wordStatsBySlot) {
            for (const auto& node : slot) {
                outFile << escapeCSVField(node.word) << "," << node.occurrences << "," << node.totalSteps << "\n";
            }
        }

        outFile.flush();
        if (!outFile.good()) {
            throw runtime_error("Error: Failed while writing output CSV file " + csvFilename);
        }

        outFile.close();
        if (outFile.fail()) {
            throw runtime_error("Error: Failed to close output CSV file " + csvFilename);
        }
    }
};

int main() {
    WordCounter counter;
    try {
        counter.processFile();
    } catch (const runtime_error& e) {
        cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
