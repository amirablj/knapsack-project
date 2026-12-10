// Knapsack 0/1 - BFS (parcours niveau par niveau)
// Compiler : g++ -O2 -o knapsack_bfs knapsack_bfs.cpp
// Lancer   : ./knapsack_bfs instances_n0020.csv items_n0020.csv 2 10
//            (2 = instances par famille, 10 = timeout en secondes)
//            5e argument optionnel : limite memoire en millions d'etats (defaut 40)
//            6e argument optionnel : nombre d'executions dont on moyenne le temps (defaut 1)
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;

int n, W, best;                       // n objets, capacite W, meilleure valeur
vector<int> poids, profit, bestObj;
Clock::time_point limite;
bool stopFlag;                        // vrai si le temps est depasse
bool memFlag;                         // vrai si la limite memoire est depassee
long long cpt;
size_t maxEtats = 40000000;           // limite memoire (nombre d'etats en file)
size_t pic;                           // nombre max d'etats stockes en meme temps

void temps() { if (++cpt % 100000 == 0 && Clock::now() > limite) stopFlag = true; }

// Un etat de l'arbre de decision : poids pris, valeur prise, objets pris (bit i = objet i+1)
struct Etat { int p, v; uint64_t masque; };

// BFS : le niveau i = decisions deja prises pour les objets 0..i-1.
// Pour chaque etat du niveau, on genere 2 fils : ne pas prendre / prendre l'objet i.
void bfs() {
    if (n > 64) { memFlag = true; return; }          // le masque tient sur 64 bits
    queue<Etat> file;
    file.push({0, 0, 0});                            // niveau 0 : sac vide
    pic = 1;

    for (int i = 0; i < n; i++) {                    // une iteration = un niveau
        size_t tailleNiveau = file.size();
        for (size_t k = 0; k < tailleNiveau; k++) {
            temps(); if (stopFlag) return;
            Etat x = file.front(); file.pop();
            file.push(x);                                            // ne pas prendre l'objet i
            if (x.p + poids[i] <= W)                                 // prendre l'objet i
                file.push({x.p + poids[i], x.v + profit[i], x.masque | (1ULL << i)});
            pic = max(pic, file.size());
            if (file.size() > maxEtats) { memFlag = true; return; }
        }
    }
    // la file contient toutes les solutions completes realisables : on garde la meilleure
    uint64_t meilleur = 0;
    while (!file.empty()) {
        Etat x = file.front(); file.pop();
        if (x.v > best) { best = x.v; meilleur = x.masque; }
    }
    for (int i = 0; i < n; i++) if (meilleur >> i & 1) bestObj.push_back(i + 1);
}

// ----- Lecture des CSV : les k premieres instances de chaque famille (meme code que le DFS) -----
struct Inst { string id, fam; int cap; vector<int> w, p; };

vector<string> split(string s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
    vector<string> r; stringstream ss(s); string c;
    while (getline(ss, c, ',')) r.push_back(c);
    return r;
}

vector<Inst> lire(string f1, string f2, int k) {
    vector<Inst> L; map<string, int> pos, parFam; string l;
    ifstream a(f1); getline(a, l);                    // instance_id,family,n,replicate,capacity
    while (getline(a, l)) {
        auto c = split(l);
        if (c.size() < 5 || parFam[c[1]]++ >= k) continue;
        pos[c[0]] = L.size();
        L.push_back({c[0], c[1], stoi(c[4]), {}, {}});
    }
    ifstream b(f2); getline(b, l);                    // instance_id,item_index,weight,profit
    while (getline(b, l)) {
        auto c = split(l);
        if (c.size() < 4) continue;
        if (!L.empty() && c[0] > L.back().id) break;  // apres la derniere instance choisie
        if (!pos.count(c[0])) continue;
        Inst& I = L[pos[c[0]]];
        I.w.push_back(stoi(c[2])); I.p.push_back(stoi(c[3]));
    }
    return L;
}

int main(int argc, char** argv) {
    if (argc < 3) { cerr << "Usage: " << argv[0] << " instances.csv items.csv [k] [timeout] [Metats]\n"; return 1; }
    int k = argc > 3 ? stoi(argv[3]) : 1;               // instances par famille
    double timeout = argc > 4 ? stod(argv[4]) : 10;     // timeout en secondes
    if (argc > 5) maxEtats = (size_t)(stod(argv[5]) * 1e6);
    int reps = argc > 6 ? max(1, stoi(argv[6])) : 1;     // nombre d'executions a moyenner
    vector<Inst> L = lire(argv[1], argv[2], k);

    for (Inst& I : L) {
        n = I.w.size(); W = I.cap; poids = I.w; profit = I.p;
        cout << "\n=== " << I.id << " [" << I.fam << "]  n=" << n << "  W=" << W << " ===\n";
        double t = 0;
        for (int r = 0; r < reps; r++) {              // plusieurs executions, on moyenne le temps
            best = 0; bestObj.clear(); stopFlag = false; memFlag = false; cpt = 0; pic = 0;
            auto t0 = Clock::now();
            limite = t0 + chrono::milliseconds((long long)(timeout * 1000));
            bfs();
            t += chrono::duration<double>(Clock::now() - t0).count();
            if (stopFlag || memFlag) break;           // timeout / memoire : on ne refait pas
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
