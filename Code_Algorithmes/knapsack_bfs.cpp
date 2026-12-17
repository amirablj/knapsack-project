
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;

int n, W, best;                       
vector<int> poids, profit, bestObj;
Clock::time_point limite;
bool stopFlag;                        
bool memFlag;                         
long long cpt;
size_t maxEtats = 40000000;          
size_t pic;                          
void temps() { if (++cpt % 100000 == 0 && Clock::now() > limite) stopFlag = true; }


struct Etat { int p, v; uint64_t masque; };


    if (n > 64) { memFlag = true; return; }        
    queue<Etat> file;
    file.push({0, 0, 0});                            
    pic = 1;

    for (int i = 0; i < n; i++) {                    
        size_t tailleNiveau = file.size();
        for (size_t k = 0; k < tailleNiveau; k++) {
            temps(); if (stopFlag) return;
            Etat x = file.front(); file.pop();
            file.push(x);                                            
            if (x.p + poids[i] <= W)                                 
                file.push({x.p + poids[i], x.v + profit[i], x.masque | (1ULL << i)});
            pic = max(pic, file.size());
            if (file.size() > maxEtats) { memFlag = true; return; }
        }
    }
   
    uint64_t meilleur = 0;
    while (!file.empty()) {
        Etat x = file.front(); file.pop();
        if (x.v > best) { best = x.v; meilleur = x.masque; }
    }
    for (int i = 0; i < n; i++) if (meilleur >> i & 1) bestObj.push_back(i + 1);
}


vector<string> split(string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
    vector<string> r; stringstream ss(s); string c;
    while (getline(ss, c, ',')) r.push_back(c);
    return r;
}

vector<Inst> lire(string f1, string f2, int k) {
    vector<Inst> L; map<string, int> pos, parFam; string l;
    ifstream a(f1); getline(a, l);                    
    while (getline(a, l)) {
        auto c = split(l);
        if (c.size() < 5 || parFam[c[1]]++ >= k) continue;
        pos[c[0]] = L.size();
        L.push_back({c[0], c[1], stoi(c[4]), {}, {}});
    }
    ifstream b(f2); getline(b, l);                    
    while (getline(b, l)) {
        auto c = split(l);
        if (c.size() < 4) continue;
        if (!L.empty() && c[0] > L.back().id) break;  
        if (!pos.count(c[0])) continue;
        Inst& I = L[pos[c[0]]];
        I.w.push_back(stoi(c[2])); I.p.push_back(stoi(c[3]));
    }
    return L;
}

int main(int argc, char** argv) {
    if (argc < 3) { cerr << "Usage: " << argv[0] << " instances.csv items.csv [k] [timeout] [Metats]\n"; return 1; }
    int k = argc > 3 ? stoi(argv[3]) : 1;               
    double timeout = argc > 4 ? stod(argv[4]) : 10;     
    if (argc > 5) maxEtats = (size_t)(stod(argv[5]) * 1e6);
    int reps = argc > 6 ? max(1, stoi(argv[6])) : 1;     
    vector<Inst> L = lire(argv[1], argv[2], k);

    for (Inst& I : L) {
        n = I.w.size(); W = I.cap; poids = I.w; profit = I.p;
        cout << "\n=== " << I.id << " [" << I.fam << "]  n=" << n << "  W=" << W << " ===\n";
        double t = 0;
        for (int r = 0; r < reps; r++) {              
            best = 0; bestObj.clear(); stopFlag = false; memFlag = false; cpt = 0; pic = 0;
            auto t0 = Clock::now();
            limite = t0 + chrono::milliseconds((long long)(timeout * 1000));
            bfs();
            t += chrono::duration<double>(Clock::now() - t0).count();
            if (stopFlag || memFlag) break;           
        }
        t /= reps;

        cout << "BFS      : ";
        if (stopFlag) { cout << "TIMEOUT (> " << timeout << " s)\n"; continue; }
        if (memFlag)  { cout << "LIMITE MEMOIRE (> " << maxEtats << " etats)\n"; continue; }
        int pt = 0; for (int x : bestObj) pt += poids[x - 1];
        cout << "valeur=" << best << "  poids=" << pt << "/" << W
             << "  temps=" << fixed << setprecision(6) << t << defaultfloat
             << " s (moy. sur " << reps << ")  pic_etats=" << pic
             << " (~" << pic * sizeof(Etat) / 1024 << " Ko)\n   objets (numero:valeur) : ";
        for (int x : bestObj) cout << x << ":" << profit[x - 1] << " ";
        cout << "\n";
    }
}
