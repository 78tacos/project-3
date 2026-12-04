#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <unordered_map>

using namespace std;

uint32_t HashCode(const string &str) {
    uint32_t h = 0;
    for (char ch : str) {
        h = h * 31u + static_cast<unsigned char>(ch);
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

    Node* findOrInsert(const string& word, int& steps) {
        for (auto& node : nodes) {
            steps++;
            if (node->word == word) {
                node->occurrences++;
                node->totalSteps += steps;
                return node.get();
            }
        }
        nodes.emplace_back(make_unique<Node>(word, steps + 1));
        return nodes.back().get();
    }

    // CSV rows follow chain insertion order.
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
    size_t tableSize;

public:
    HashTable(size_t size) : table(size > 0 ? size : 1), tableSize(size > 0 ? size : 1) {}

    void insert(const string& word) {
        size_t index = static_cast<size_t>(HashCode(word)) % tableSize;
        int steps = 0;
        table[index].findOrInsert(word, steps);
    }

    // One vector per bucket, in insertion order.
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
    const string filename = "LittleWomen.txt"; // working directory

public:
    void processFile() {
        for (int size : tableSizes) {
            HashTable hashTable(size);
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
            cout << "Hash table of size " << size << " processed and saved to CSV.\n";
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
    } catch (const runtime_error& e) { // file missing or unreadable
        cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
