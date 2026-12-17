
#include <bits/stdc++.h>
using namespace std;
using Clock = chrono::steady_clock;

int n, W, best;                       
vector<int> poids, profit, bestObj, cur;
Clock::time_point limite;
bool stopFlag;                        
long long cpt;

void temps() { if (++cpt % 100000 == 0 && Clock::now() > limite) stopFlag = true; }

void dfsRec(int i, int p, int v) {
    temps(); if (stopFlag) return;
    if (i == n) { if (v > best) { best = v; bestObj = cur; } return; }  
    if (p + poids[i] <= W) {                                            
        cur.push_back(i + 1);
        dfsRec(i + 1, p + poids[i], v + profit[i]);
        cur.pop_back();                                                 
    }
    dfsRec(i + 1, p, v);                                                
}


struct Noeud { int i, p, v; vector<int> obj; };
void dfsIte() {
    vector<Noeud> pile = {{0, 0, 0, {}}};
    while (!pile.empty() && !stopFlag) {
        temps();
        Noeud x = pile.back(); pile.pop_back();
        if (x.i == n) { if (x.v > best) { best = x.v; bestObj = x.obj; } continue; }
        pile.push_back({x.i + 1, x.p, x.v, x.obj});                     
        if (x.p + poids[x.i] <= W) {                                    
            vector<int> o = x.obj; o.push_back(x.i + 1);
            pile.push_back({x.i + 1, x.p + poids[x.i], x.v + profit[x.i], o});
        }
    }
struct Inst { string id, fam; int cap; vector<int> w, p; };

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
    int k = argc > 3 ? stoi(argv[3]) : 1;               
    double timeout = argc > 4 ? stod(argv[4]) : 10;     
    vector<Inst> L = lire(argv[1], argv[2], k);

    for (Inst& I : L) {
        n = I.w.size(); W = I.cap; poids = I.w; profit = I.p;
        cout << "\n=== " << I.id << " [" << I.fam << "]  n=" << n << "  W=" << W << " ===\n";
        for (int m = 0; m < 2; m++) {                 
            best = 0; bestObj.clear(); cur.clear(); stopFlag = false; cpt = 0;
            auto t0 = Clock::now();
            limite = t0 + chrono::milliseconds((long long)(timeout * 1000));
            if (m == 0) dfsRec(0, 0, 0); else dfsIte();
            double t = chrono::duration<double>(Clock::now() - t0).count();

            cout << (m == 0 ? "Recursif : " : "Iteratif : ");
            if (stopFlag) { cout << "TIMEOUT (> " << timeout << " s)\n"; continue; }
            int pt = 0; for (int x : bestObj) pt += poids[x - 1];
            cout << "valeur=" << best << "  poids=" << pt << "/" << W
                 << "  temps=" << fixed << setprecision(6) << t << defaultfloat << " s\n   objets (numero:valeur) : ";
            for (int x : bestObj) cout << x << ":" << profit[x - 1] << " ";
            cout << "\n";
        }
    }
}
