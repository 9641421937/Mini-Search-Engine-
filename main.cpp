#include <bits/stdc++.h>
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;

unordered_set<string> stopwords = {"is","and","the","a","of","in","on","to"};

string normalize(const string &word) {
    string res;
    for (char c : word) {
        if (isalpha(c)) res += tolower(c);
    }
    return res;
}

class SearchEngine {
    vector<string> documents;
    vector<int> docWordCount;
    unordered_map<string, vector<pair<int, vector<int>>>> index;

public:
    void addDocument(const string& filename, int docID) {
        ifstream in(filename);
        if (!in) { cerr << "Error: Cannot open " << filename << "\n"; return; }
        documents.push_back(filename);

        unordered_map<string, vector<int>> positions;
        string word; int pos = 0, totalWords = 0;

        while (in >> word) {
            word = normalize(word);
            if (word.empty() || stopwords.count(word)) continue;
            positions[word].push_back(pos);
            totalWords++;
            pos++;
        }
        docWordCount.push_back(totalWords);

        for (auto &p : positions) {
            index[p.first].push_back({docID, p.second});
        }
    }

    // Multi-word + phrase search
    void search(const string& query) {
        if (query.front() == '"' && query.back() == '"') {
            phraseSearch(query.substr(1, query.size()-2));
        } else {
            multiWordSearch(query);
        }
    }

    void multiWordSearch(const string& query) {
        vector<string> words;
        stringstream ss(query); string w;
        while (ss >> w) {
            w = normalize(w);
            if (!w.empty() && !stopwords.count(w)) words.push_back(w);
        }
        if (words.empty()) { cout << "No valid query terms.\n"; return; }

        int N = documents.size();
        unordered_map<int,double> scores;

        for (string q : words) {
            if (index.find(q) == index.end()) continue;
            auto results = index[q];
            int df = results.size();
            double idf = log((double)N / (1 + df));

            for (auto &p : results) {
                int docID = p.first;
                int freq = p.second.size();
                double tf = (double)freq / docWordCount[docID];
                scores[docID] += tf * idf;
            }
        }

        vector<pair<string,double>> ranked;
        for (auto &p : scores) {
            ranked.push_back({documents[p.first], p.second / docWordCount[p.first]}); // normalization
        }

        sort(ranked.begin(), ranked.end(), [](auto &a, auto &b){
            return a.second > b.second;
        });

        cout << "Results:\n";
        for (auto &p : ranked) {
            cout << " - " << p.first << " (score: " << p.second << ")\n";
        }
    }

    void phraseSearch(const string& phrase) {
        vector<string> words;
        stringstream ss(phrase); string w;
        while (ss >> w) {
            w = normalize(w);
            if (!w.empty() && !stopwords.count(w)) words.push_back(w);
        }
        if (words.empty()) { cout << "No valid phrase.\n"; return; }

        if (index.find(words[0]) == index.end()) {
            cout << "Phrase not found.\n"; return;
        }

        vector<pair<int,double>> matches;

        for (auto &entry : index[words[0]]) {
            int docID = entry.first;
            auto positions = entry.second;

            for (int pos : positions) {
                bool found = true;
                for (int i=1; i<words.size(); i++) {
                    auto it = find(index[words[i]][0].second.begin(),
                                   index[words[i]][0].second.end(),
                                   pos+i);
                    if (it == index[words[i]][0].second.end()) { found = false; break; }
                }
                if (found) {
                    matches.push_back({docID, 1.0});
                    break;
                }
            }
        }

        if (matches.empty()) cout << "Phrase not found.\n";
        else {
            cout << "Phrase found in:\n";
            for (auto &m : matches) cout << " - " << documents[m.first] << "\n";
        }
    }
};

int main() {
    SearchEngine engine;
    int docID = 0;

    string folder = "docs"; // folder with text files
    for (auto& entry : fs::directory_iterator(folder)) {
        if (entry.path().extension() == ".txt") {
            engine.addDocument(entry.path().string(), docID++);
        }
    }

    string query;
    cout << "Enter search query (use quotes for phrase search): ";
    getline(cin, query);

    engine.search(query);
    return 0;
}
