#include "benchmark.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <cmath>

using namespace std;
// Compatibility helpers for older Windows MinGW/G++ installations that lack <filesystem>.
static bool pathExists(const string& path) {
    ifstream f(path, ios::binary);
    return f.good();
}
static void ensureResultsDirectory() {
    // Safe fixed command; works in Windows PowerShell/CMD.
    system("if not exist results mkdir results");
}
static bool copyFileCompat(const string& from, const string& to) {
    ifstream in(from, ios::binary);
    if (!in) return false;
    ofstream out(to, ios::binary | ios::trunc);
    if (!out) return false;
    out << in.rdbuf();
    return in.good() || in.eof();
}
static string fileStemCompat(const string& path) {
    size_t slash = path.find_last_of("/\\");
    string name = (slash == string::npos) ? path : path.substr(slash + 1);
    size_t dot = name.find_last_of('.');
    if (dot != string::npos) name = name.substr(0, dot);
    return name;
}

static const vector<string> ALGORITHMS = {
    "Merge Sort", "Quick Sort", "Heap Sort", "Hybrid Merge", "Hybrid Quick"
};
static const vector<string> DATASETS = {
    "Random", "Sorted", "Reverse", "NearlySorted", "Duplicates"
};

static void writeHeader(ofstream& f) {
    f << "Algorithm,Dataset,Size,Time_ms,Comparisons,Moves,Swaps,Correct,Threshold\n";
}
static void writeResult(ofstream& f, const BenchmarkResult& r) {
    f << r.algorithm << ',' << r.dataset << ',' << r.size << ',' << fixed << setprecision(6)
      << r.timeMs << ',' << r.comparisons << ',' << r.moves << ',' << r.swaps << ','
      << (r.correct ? "true" : "false") << ',' << r.threshold << '\n';
}
static string trim(string s) {
    size_t a=s.find_first_not_of(" \t\r\n");
    if(a==string::npos) return "";
    size_t b=s.find_last_not_of(" \t\r\n");
    return s.substr(a,b-a+1);
}
static vector<string> splitCsvLine(const string& line) {
    // Project CSV fields do not contain commas or quoted values.
    vector<string> fields; string field;
    for(char c: line) { if(c==',') { fields.push_back(trim(field)); field.clear(); } else field+=c; }
    fields.push_back(trim(field)); return fields;
}
struct Row {
    string algorithm, dataset;
    int size=0, threshold=0;
    double time=0;
    long long comparisons=0;
    bool correct=false;
};
static bool truthy(string s) {
    transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return static_cast<char>(tolower(c));});
    return s=="true" || s=="1" || s=="yes";
}
static vector<Row> readRows(const string& path) {
    ifstream in(path);
    if(!in) throw runtime_error("Cannot open CSV: "+path);
    string line; getline(in,line); vector<Row> rows;
    while(getline(in,line)) {
        auto f=splitCsvLine(line); if(f.size()<9) continue;
        try {
            Row r; r.algorithm=f[0]; r.dataset=f[1]; r.size=stoi(f[2]); r.time=stod(f[3]);
            r.comparisons=stoll(f[4]); r.correct=truthy(f[7]); r.threshold=stoi(f[8]);
            if(isfinite(r.time) && r.time>=0 && r.size>0) rows.push_back(r);
        } catch(...) { /* Skip malformed CSV rows, but continue reading the file. */ }
    }
    return rows;
}
static bool dominates(const Row& a,const Row& b) {
    return a.time<=b.time && a.comparisons<=b.comparisons &&
           (a.time<b.time || a.comparisons<b.comparisons);
}
static void analyzeCsv(const string& path) {
    vector<Row> rows=readRows(path);
    if(rows.empty()) { cout<<"No valid benchmark rows found in "<<path<<"\n"; return; }
    // Compare only matching dataset and input size. Incorrect runs are never candidates.
    vector<string> groups;
    for(const auto& r:rows) {
        if(!r.correct) continue;
        string key=r.dataset+"|"+to_string(r.size);
        if(find(groups.begin(),groups.end(),key)==groups.end()) groups.push_back(key);
    }
    if(groups.empty()) { cout<<"No correct benchmark results available; no winner recommended.\n"; return; }

    ensureResultsDirectory();
    string stem=fileStemCompat(path);
    string recommendationPath="results/recommendations_"+stem+".csv";
    ofstream out(recommendationPath);
    if(!out) throw runtime_error("Cannot write recommendation CSV: "+recommendationPath);
    out<<"SourceCSV,Dataset,Size,Algorithm,Time_ms,Comparisons,Threshold,Pareto,NormalizedBalancedScore,Recommended\n";
    cout<<"\n=== SMARTSORT PARETO RECOMMENDATIONS ===\nSource: "<<path<<"\n";
    for(const string& key:groups) {
        size_t bar=key.find('|'); string ds=key.substr(0,bar); int n=stoi(key.substr(bar+1));
        vector<Row> candidates;
        for(const auto& r:rows) if(r.correct && r.dataset==ds && r.size==n) candidates.push_back(r);
        if(candidates.empty()) continue;
        double minT=candidates[0].time,maxT=minT;
        long long minC=candidates[0].comparisons,maxC=minC;
        for(const auto& r:candidates) { minT=min(minT,r.time); maxT=max(maxT,r.time); minC=min(minC,r.comparisons); maxC=max(maxC,r.comparisons); }
        vector<bool> front(candidates.size(),true);
        for(size_t i=0;i<candidates.size();++i)
            for(size_t j=0;j<candidates.size();++j)
                if(i!=j && dominates(candidates[j],candidates[i])) { front[i]=false; break; }
        vector<double> scores(candidates.size(),numeric_limits<double>::infinity());
        for(size_t i=0;i<candidates.size();++i) if(front[i]) {
            double nt=(maxT==minT)?0.0:(candidates[i].time-minT)/(maxT-minT);
            double nc=(maxC==minC)?0.0:static_cast<double>(candidates[i].comparisons-minC)/static_cast<double>(maxC-minC);
            scores[i]=(nt+nc)/2.0; // Equal weight to normalized time and comparisons.
        }
        size_t winner=candidates.size();
        for(size_t i=0;i<candidates.size();++i) if(front[i] &&
            (winner==candidates.size() || scores[i]<scores[winner] ||
             (scores[i]==scores[winner] && candidates[i].time<candidates[winner].time))) winner=i;
        cout<<"\nDataset: "<<ds<<" | Size: "<<n<<"\n";
        cout<<left<<setw(17)<<"Algorithm"<<right<<setw(13)<<"Time (ms)"<<setw(16)<<"Comparisons"<<setw(11)<<"Threshold"<<setw(10)<<"Pareto"<<setw(12)<<"Score"<<"\n";
        for(size_t i=0;i<candidates.size();++i) {
            cout<<left<<setw(17)<<candidates[i].algorithm<<right<<setw(13)<<fixed<<setprecision(4)<<candidates[i].time
                <<setw(16)<<candidates[i].comparisons<<setw(11)<<(candidates[i].threshold>0?to_string(candidates[i].threshold):"-")<<setw(10)<<(front[i]?"YES":"NO");
            if(front[i]) cout<<setw(12)<<setprecision(4)<<scores[i]; else cout<<setw(12)<<"-";
            if(i==winner) cout<<"  <-- BALANCED WINNER";
            cout<<"\n";
            out<<path<<','<<ds<<','<<n<<','<<candidates[i].algorithm<<','<<fixed<<setprecision(6)
               <<candidates[i].time<<','<<candidates[i].comparisons<<','<<candidates[i].threshold<<','
               <<(front[i]?"true":"false")<<','<<(front[i]?to_string(scores[i]):"")<<','
               <<(i==winner?"true":"false")<<'\n';
        }
        if(winner<candidates.size()) {
            cout<<"Recommendation: "<<candidates[winner].algorithm;
            if(candidates[winner].threshold>0) cout<<" with threshold "<<candidates[winner].threshold;
            cout<<" (balanced normalized score; lower is better). This recommendation applies to this dataset and size.\n";
        }
    }
    cout<<"\nRecommendation report saved to "<<recommendationPath<<"\n";
}
static void runCustom() {
    int n=0, reps=3;
    cout<<"Array size (1 to 2000000): "; cin>>n;
    if(!cin || n<1 || n>2000000) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Invalid size.\n"; return; }
    cout<<"Dataset (1 Random, 2 Sorted, 3 Reverse, 4 NearlySorted, 5 Duplicates): ";
    int d; cin>>d;
    if(!cin || d<1 || d>5) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Invalid dataset choice.\n"; return; }
    cout<<"Timing repetitions (minimum 1, default 3): "; cin>>reps;
    if(!cin) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(),'\n'); cout<<"Invalid input.\n"; return; }
    reps=max(1,reps);

    ensureResultsDirectory();
    const string ds=DATASETS[static_cast<size_t>(d-1)];
    const string path="results/custom_benchmark_results.csv";
    if(pathExists(path)) {
        copyFileCompat(path,"results/custom_benchmark_results_previous.csv");
        cout<<"Previous custom results backed up to results/custom_benchmark_results_previous.csv\n";
    }
    ofstream csv(path,ios::trunc);
    if(!csv) { cout<<"Cannot open "<<path<<"\n"; return; }
    writeHeader(csv);
    auto input=makeDataset(n,ds,20261104u+static_cast<unsigned int>(n)+static_cast<unsigned int>(d));
    const vector<int> thresholds={8,16,24,32,48,64,96,128};
    cout<<"\nTesting standard algorithms and automatically tuning hybrid thresholds...\n";
    cout<<"Thresholds tested: 8, 16, 24, 32, 48, 64, 96, 128\n\n";
    for(const string& alg: {string("Merge Sort"),string("Quick Sort"),string("Heap Sort")}) {
        auto r=benchmarkOne(alg,ds,input,0,reps); writeResult(csv,r);
        cout<<left<<setw(17)<<alg<<right<<setw(10)<<fixed<<setprecision(4)<<r.timeMs
            <<" ms comparisons="<<r.comparisons<<" correct="<<(r.correct?"YES":"NO")<<"\n";
        if(!r.correct) cout<<"WARNING: incorrect result excluded from recommendations.\n";
    }
    for(int t:thresholds) {
        for(const string& alg: {string("Hybrid Merge"),string("Hybrid Quick")}) {
            auto r=benchmarkOne(alg,ds,input,t,reps); writeResult(csv,r);
            cout<<left<<setw(17)<<alg<<right<<setw(10)<<fixed<<setprecision(4)<<r.timeMs
                <<" ms comparisons="<<r.comparisons<<" threshold="<<t
                <<" correct="<<(r.correct?"YES":"NO")<<"\n";
            if(!r.correct) cout<<"WARNING: incorrect result excluded from recommendations.\n";
        }
    }
    csv.close();
    analyzeCsv(path);
}
static void runFullBenchmark(int threshold,int repetitions) {
    ensureResultsDirectory();
    // Keep a recoverable copy before replacing the primary full-suite CSV.
    if(pathExists("results/benchmark_results.csv")) {
        copyFileCompat("results/benchmark_results.csv","results/benchmark_results_previous.csv");
        cout<<"Previous benchmark CSV backed up to results/benchmark_results_previous.csv\n";
    }
    if(pathExists("results/threshold_results.csv")) {
        copyFileCompat("results/threshold_results.csv","results/threshold_results_previous.csv");
        cout<<"Previous threshold CSV backed up to results/threshold_results_previous.csv\n";
    }
    const vector<int> sizes={1000,5000,10000,50000,100000};
    ofstream csv("results/benchmark_results.csv");
    if(!csv) throw runtime_error("Could not open results/benchmark_results.csv. Run from the SmartSort project folder.");
    writeHeader(csv);
    cout<<"\nSMARTSORT: FULL BENCHMARK\nThreshold: "<<threshold<<" | repetitions: "<<repetitions<<"\n";
    for(const string& dataset:DATASETS) for(int n:sizes) {
        cout<<"\nDataset: "<<dataset<<" | Elements: "<<n<<"\n";
        auto input=makeDataset(n,dataset,20261014u+static_cast<unsigned int>(n)+static_cast<unsigned int>(dataset.size()));
        for(const string& alg:ALGORITHMS) {
            auto r=benchmarkOne(alg,dataset,input,threshold,repetitions); writeResult(csv,r);
            cout<<"  "<<left<<setw(17)<<alg<<right<<setw(10)<<fixed<<setprecision(3)<<r.timeMs
                <<" ms comparisons="<<r.comparisons<<" correct="<<(r.correct?"YES":"NO")<<"\n";
            if(!r.correct) throw runtime_error("Correctness check failed for "+alg);
        }
    }
    csv.close();
    ofstream tcsv("results/threshold_results.csv");
    if(!tcsv) throw runtime_error("Could not open results/threshold_results.csv");
    writeHeader(tcsv);
    const vector<int> thresholds={8,16,24,32,48,64,96,128};
    const vector<int> thresholdSizes={10000,50000,100000};
    cout<<"\nThreshold experiment...\n";
    for(int n:thresholdSizes) {
        auto input=makeDataset(n,"Random",98765u+static_cast<unsigned int>(n));
        for(int t:thresholds) for(const string& alg:{string("Hybrid Merge"),string("Hybrid Quick")}) {
            auto r=benchmarkOne(alg,"Random",input,t,repetitions); writeResult(tcsv,r);
            cout<<"  "<<alg<<" threshold="<<t<<" size="<<n<<" time="<<fixed<<setprecision(3)<<r.timeMs<<" ms\n";
            if(!r.correct) throw runtime_error("Threshold correctness check failed for "+alg);
        }
    }
    tcsv.close();
    cout<<"\nFull benchmark and threshold experiment saved.\n";
    analyzeCsv("results/benchmark_results.csv");
}
int main(int argc,char* argv[]) {
    try {
        int threshold=32,repetitions=3;
        if(argc>1) threshold=max(2,stoi(argv[1]));
        if(argc>2) repetitions=max(1,stoi(argv[2]));
        if(argc>3) {
            string mode=argv[3];
            if(mode=="--analyze") { analyzeCsv(argc>4?argv[4]:"results/benchmark_results.csv"); return 0; }
            if(mode=="--custom") { runCustom(); return 0; }
            if(mode=="--full") { runFullBenchmark(threshold,repetitions); return 0; }
            if(mode=="--both") {
                string previous=pathExists("results/benchmark_results.csv")?"results/benchmark_results.csv":"";
                runFullBenchmark(threshold,repetitions);
                if(!previous.empty() && pathExists("results/benchmark_results_previous.csv")) {
                    cout<<"\nAnalyzing preserved earlier CSV too...\n";
                    analyzeCsv("results/benchmark_results_previous.csv");
                }
                return 0;
            }
            cerr<<"Unknown mode. Use --full, --custom, --analyze [csv-path], or --both.\n"; return 2;
        }
        cout<<"\n========== SMARTSORT 2.0 ==========\n"
            <<"1. Full benchmark + threshold experiment + recommendation\n"
            <<"2. Custom benchmark + automatic threshold tuning + recommendation\n"
            <<"3. Analyze existing CSV (no new benchmark)\n"
            <<"4. Full benchmark + analyze new and previous CSV (both modes)\n"
            <<"Choice: ";
        int choice; cin>>choice;
        if(!cin) { cerr<<"Invalid menu choice.\n"; return 2; }
        if(choice==1) runFullBenchmark(threshold,repetitions);
        else if(choice==2) runCustom();
        else if(choice==3) {
            string path; cout<<"CSV path [results/benchmark_results.csv]: ";
            cin.ignore(numeric_limits<streamsize>::max(),'\n'); getline(cin,path);
            if(trim(path).empty()) path="results/benchmark_results.csv";
            analyzeCsv(path);
        } else if(choice==4) {
            runFullBenchmark(threshold,repetitions);
            if(pathExists("results/benchmark_results_previous.csv")) analyzeCsv("results/benchmark_results_previous.csv");
        } else { cout<<"Choose 1, 2, 3, or 4.\n"; return 2; }
    } catch(const exception& e) { cerr<<"ERROR: "<<e.what()<<"\n"; return 1; }
    cout<<"\nFinished. Run: python graphs/graphs.py\n";
    return 0;
}
