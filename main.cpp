#include <bits/stdc++.h>
using namespace std;

// BufferedReader class
// reads file using a fixed size buffer, so we dont load the whole file
// only buffer_size bytes are kept in memory at a time
class BufferedReader {
public:
    BufferedReader(const string& filename, size_t buffer_size)
        : input_file(filename, ios::binary),
          buffer(buffer_size),
          buffer_pos(0),
          valid_bytes(0)
    {
        if (!input_file.is_open())
            throw runtime_error("Cannot open file: " + filename);
    }

    ~BufferedReader() {
        if (input_file.is_open())
            input_file.close();
    }

    // get next byte from buffer
    // if buffer is empty it refills automatically
    bool getChar(char& c) {
        if (buffer_pos >= valid_bytes) {
            if (!refill())
                return false;   // reached end of file
        }

        c = buffer[buffer_pos++];
        return true;
    }

private:
    ifstream input_file;    
    vector<char> buffer;   
    size_t buffer_pos;      
    size_t valid_bytes;  

    // reads next chunk from disk into buffer
    bool refill() {
        input_file.read(buffer.data(), buffer.size());
        valid_bytes = input_file.gcount();
        buffer_pos = 0;
        return valid_bytes > 0;
    }
};

// Tokenizer
// uses BufferedReader to get words one at a time
// non alphanumeric chars are treated as delimiters
// converts everything to lowercase

class Tokenizer {
public:
    Tokenizer(BufferedReader& reader) : buffer_Reader(reader) {}

    // puts next word into word string
    // returns false if no more words left
    bool nextWord(string& word) {
        word.clear();

        char c;
        bool in_word = false;

        while (buffer_Reader.getChar(c)) {

            // check if its a letter or digit
            bool is_alnum = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'));
            if (is_alnum) {
                // convert uppercase to lowercase (diff between A and a in ascii is 32)
                if (c >= 'A' && c <= 'Z')
                    c = c + 32;
                word.push_back(c);
                in_word = true;
            }
            else {
                // not alphanumeric so word ended, return it
                if (in_word)
                    return true;
            }
        }

        // if file ended mid word still return that word
        return !word.empty();
    }

private:
    BufferedReader& buffer_Reader;
};

// Indexer class
// stores word frequencies in a hashmap
// memory only depends on number of unique words not file size

class Indexer {
public:

    // add word to index or increment count if already exists
    void addWord(const string& word) {
        freq[word]++;
    }
    
    // returns count for given word, 0 if not found
    size_t getCount(const string& word) const {
        auto it = freq.find(word);
        if (it == freq.end()) return 0;
        return it->second;
    }

    // returns the whole map, needed for topk query
    const unordered_map<string,size_t>& getMap() const {
        return freq;
    }

private:
    unordered_map<string,size_t> freq;  // word -> count
};

// VersionManager
// basically just holds multiple indexers, one per file version
// vi_map maps version name to its indexer

class VersionManager {
public:

    // store indexer with a version name
    void addVersion(const string& name,const Indexer& idx) {
        vi_map[name] = idx;
    }

    // get indexer by version name
    // throws error if version doesnt exist
    const Indexer& getVersion(const string& name) const {

        auto it = vi_map.find(name);

        if (it == vi_map.end())
            throw runtime_error("Version not found: " + name);

        return it->second;
    }

private:
    unordered_map<string,Indexer> vi_map;
};

// Query - abstract base class
// all query types inherit from this
// execute() is pure virtual so each subclass has to implement it
// this allows us to use polymorphism in main
class Query {
public:
    virtual ~Query() = default;
    virtual void execute(const VersionManager& vm) const = 0;
};

// WordCountQuery
// just looks up frequency of a word in given version and prints it
// v_name = version name, targetword = word we want count for

class WordCountQuery : public Query {

public:
    WordCountQuery(const string& version,const string& word)
        : v_name(version), targetword(word) {}

    void execute(const VersionManager& vm) const override {

        const Indexer& idx = vm.getVersion(v_name);

        size_t count = idx.getCount(targetword);

        cout << "Version: " << v_name << "\n";
        cout << "Count: " << count << "\n";
    }

private:
    string v_name;
    string targetword;
};

// DiffQuery
// finds difference in word frequency between two versions
// result = count in vs2 minus count in vs1 (can be negative)
// using long long to avoid issues with unsigned subtraction

class DiffQuery : public Query {

public:
    DiffQuery(const string& v1,const string& v2,const string& word)
        : vs1(v1), vs2(v2), targetword(word) {}

    void execute(const VersionManager& vm) const override {

        const Indexer& idx1 = vm.getVersion(vs1);
        const Indexer& idx2 = vm.getVersion(vs2);

        // cast to long long otherwise subtraction underflows if vs2 < vs1
        long long diff =
            (long long)idx2.getCount(targetword) -
            (long long)idx1.getCount(targetword);

        cout << "Difference (" << vs2 << " - " << vs1 << "): " << diff << "\n";
    }

private:
    string vs1;
    string vs2;
    string targetword;
};

// TopKQuery
// gets top K words by frequency from a version
// if two words have same count, sort alphabetically

class TopKQuery : public Query {

public:
    TopKQuery(const string& version,size_t k)
        : v_name(version), K(k) {}

    void execute(const VersionManager& vm) const override {

        const Indexer& idx = vm.getVersion(v_name);

        // copy map to vector so we can sort it
        const auto& freq_map = idx.getMap();
        vector<pair<string,size_t>> items(freq_map.begin(), freq_map.end());

        // sort by count descending, alphabetical for ties
        sort(items.begin(), items.end(),
        [](const auto& a,const auto& b){
            if(a.second != b.second)
                return a.second > b.second;
            return a.first < b.first;
        });

        // keep only top K
        if(items.size() > K)
            items.resize(K);

        cout << "Top-" << K << " words in version " << v_name << ":\n";

        for(const auto& p : items)
            cout << p.first << " " << p.second << "\n";
    }

private:
    string v_name;
    size_t K;
};

// overloaded printResult functions (required by assignment)
void printResult(int count) {
    cout << count << "\n";
}

void printResult(const vector<pair<string,size_t>>& top) {
    for(const auto& p : top)
        cout << p.first << ": " << p.second << "\n";
}

// template function to print any container of pairs (required by assignment)
template<typename Container>
void printPairs(const Container& c,const string& sep=": ") {
    for(const auto& p : c)
        cout << p.first << sep << p.second << "\n";
}

// ProgramArgs struct
// holds all the command line arguments after parsing
// valid() checks if args make sense for the query type

struct ProgramArgs {

    string file1;
    string file2;

    string version1;
    string version2;

    size_t buffer_kb = 0;

    string query_type;
    string word;

    size_t top_k = 0;

    bool valid() const {

        // buffer must be between 256 and 1024 KB
        if(buffer_kb < 256 || buffer_kb > 1024)
            return false;

        if(query_type == "word")
            return !file1.empty() && !version1.empty() && !word.empty();

        if(query_type == "diff")
            return !file1.empty() && !file2.empty()
                   && !version1.empty() && !version2.empty()
                   && !word.empty();

        if(query_type == "top")
            return !file1.empty() && !version1.empty() && top_k > 0;

        return false;
    }
};


// parseArguments
// goes through argv and fills ProgramArgs
// word is lowercased here so it matches tokens in the index

ProgramArgs parseArguments(int argc,char* argv[]) {

    ProgramArgs args;

    for(int i=1;i<argc;i++){

        string arg = argv[i];

        if(arg == "--file" && i+1 < argc)
            args.file1 = argv[++i];

        else if(arg == "--file1" && i+1 < argc)
            args.file1 = argv[++i];

        else if(arg == "--file2" && i+1 < argc)
            args.file2 = argv[++i];

        else if(arg == "--version" && i+1 < argc)
            args.version1 = argv[++i];

        else if(arg == "--version1" && i+1 < argc)
            args.version1 = argv[++i];

        else if(arg == "--version2" && i+1 < argc)
            args.version2 = argv[++i];

        else if(arg == "--buffer" && i+1 < argc)
            args.buffer_kb = stoul(argv[++i]);

        else if(arg == "--query" && i+1 < argc)
            args.query_type = argv[++i];

        else if(arg == "--word" && i+1 < argc){
            args.word = argv[++i];
            // lowercase the word so it matches stored tokens
            for(char& c : args.word)
                c = tolower(c);
        }

        else if(arg == "--top" && i+1 < argc)
            args.top_k = stoul(argv[++i]);

        else
            throw runtime_error("Unknown or incomplete argument: " + arg);
    }

    if(!args.valid())
        throw runtime_error("Invalid or missing arguments");

    return args;
}


// buildIndex
// connects BufferedReader -> Tokenizer -> Indexer
// reads through the whole file and builds the frequency map

Indexer buildIndex(const string& filename,size_t buffer_bytes){

    BufferedReader reader(filename,buffer_bytes);
    Tokenizer tokenizer(reader);
    Indexer index;
    string word;

    // keep reading words until file is done
    while(tokenizer.nextWord(word))
        index.addWord(word);

    return index;
}

// main function
// parses args, builds indexes, runs the query and prints time

int main(int argc,char* argv[]){

    try{

        auto start_time = chrono::steady_clock::now();

        ProgramArgs args = parseArguments(argc,argv);

        // convert kb to bytes
        size_t buffer_bytes = args.buffer_kb * 1024;

        VersionManager vm;

        // build index for file1
        if(!args.file1.empty()){
            Indexer idx1 = buildIndex(args.file1,buffer_bytes);
            vm.addVersion(args.version1,idx1);
        }

        // build index for file2 (only needed for diff query)
        if(!args.file2.empty()){
            Indexer idx2 = buildIndex(args.file2,buffer_bytes);
            vm.addVersion(args.version2,idx2);
        }

        // create the right query object based on query type
        unique_ptr<Query> query;

        if(args.query_type == "word")
            query = make_unique<WordCountQuery>(args.version1,args.word);

        else if(args.query_type == "diff")
            query = make_unique<DiffQuery>(args.version1,args.version2,args.word);

        else if(args.query_type == "top")
            query = make_unique<TopKQuery>(args.version1,args.top_k);

        else
            throw runtime_error("Unsupported query type");

        // run query using virtual dispatch
        query->execute(vm);

        cout << "Buffer Size (KB): " << args.buffer_kb << "\n";

        // print total time taken
        auto end_time = chrono::steady_clock::now();
        chrono::duration<double> elapsed = end_time - start_time;
        cout << "Execution Time (s): " << elapsed.count() << "\n";
    }

    catch(const exception& e){
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
