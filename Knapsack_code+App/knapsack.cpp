// =====================================================================
//  PROJET KNAPSACK - PROGRAMME PRINCIPAL
//  Compiler : g++ -O2 -std=c++17 -o knapsack knapsack.cpp
//  Lancer   : ./knapsack dossier_du_dataset
//             (le dossier peut contenir les fichiers instances_nXXXX.csv et
//              items_nXXXX.csv directement ou dans des sous-dossiers)
//
//  Les algorithmes des 4 membres sont recopies tels quels dans leur
//  "namespace" (dfs, bfs, dp, glouton). Les ajouts faits pour les brancher
//  ici sont marques par le mot AJOUT dans les commentaires.
// =====================================================================
#include <bits/stdc++.h>
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;
using Clock = chrono::steady_clock;

// ---------------------------------------------------------------------
//  Une instance du dataset (indices 0..n-1 ; les numeros affiches = indice+1)
// ---------------------------------------------------------------------
struct Instance { string id, fam; int n, cap; vector<int> w, p; };

// =====================================================================
//  MEMBRE 1 : DFS (recursif et iteratif)  -- code du membre 1
// =====================================================================
namespace dfs {
int n, W, best;                       // n objets, capacite W, meilleure valeur
vector<int> poids, profit, bestObj, cur;
Clock::time_point limite;
bool stopFlag;                        // vrai si le temps est depasse
long long cpt;
size_t picPile;                       // AJOUT : taille max de la pile (pour la memoire)

void temps() { if (++cpt % 100000 == 0 && Clock::now() > limite) stopFlag = true; }

// DFS RECURSIF : i = objet a decider, p = poids pris, v = valeur prise, cur = objets pris
void dfsRec(int i, int p, int v) {
    temps(); if (stopFlag) return;
    if (i == n) { if (v > best) { best = v; bestObj = cur; } return; }   // solution complete
    if (p + poids[i] <= W) {                                            // 1) prendre l'objet i
        cur.push_back(i + 1);
        dfsRec(i + 1, p + poids[i], v + profit[i]);
        cur.pop_back();                                                 //    backtracking
    }
    dfsRec(i + 1, p, v);                                                // 2) ne pas le prendre
}

// DFS ITERATIF : une pile de noeuds remplace la recursion (Noeud = un etat de l'arbre)
struct Noeud { int i, p, v; vector<int> obj; };
void dfsIte() {
    vector<Noeud> pile = {{0, 0, 0, {}}};// on commence par la racine
    while (!pile.empty() && !stopFlag) {
        temps();
        Noeud x = pile.back(); pile.pop_back();// on depile le dernier noeud ajoute
        if (x.i == n) { if (x.v > best) { best = x.v; bestObj = x.obj; } continue; }
        pile.push_back({x.i + 1, x.p, x.v, x.obj});                     // ne pas prendre (traite en 2e)
        if (x.p + poids[x.i] <= W) {                                    // prendre (traite en 1er)
            vector<int> o = x.obj; o.push_back(x.i + 1);
            pile.push_back({x.i + 1, x.p + poids[x.i], x.v + profit[x.i], o});
        }
        picPile = max(picPile, pile.size());                            // AJOUT
    }
}

// AJOUT : prepare une execution sur l'instance I
void preparer(const Instance& I) {
    n = I.n; W = I.cap; poids = I.w; profit = I.p;
    best = 0; bestObj.clear(); cur.clear(); stopFlag = false; cpt = 0; picPile = 0;
}
}

// =====================================================================
//  MEMBRE 4 : BFS  -- code du membre 4
// =====================================================================
namespace bfs {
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

// AJOUT : prepare une execution sur l'instance I
void preparer(const Instance& I) {
    n = I.n; W = I.cap; poids = I.w; profit = I.p;
    best = 0; bestObj.clear(); stopFlag = false; memFlag = false; cpt = 0; pic = 0;
}
}

// =====================================================================
//  MEMBRE 2 : PROGRAMMATION DYNAMIQUE  -- code du membre 2
// =====================================================================
namespace dp {
struct Item { int index; int weight; int profit; };
struct Result { long long value; vector<int> selected; long long states; };

Clock::time_point limite;   // AJOUT : temps maximal
bool stop;                  // AJOUT : vrai si le temps est depasse

// 1. TOP-DOWN - MEMOIZATION
Result knapsackTopDown(const vector<Item>& items, int capacity) {
    int n = items.size();
    vector<vector<long long>> memo(n + 1, vector<long long>(capacity + 1, -1));
    long long states = 0;

    function<long long(int, int)> solve = [&](int i, int remaining) -> long long {
        if (stop) return 0;                                   // AJOUT
        if (i == n) return 0;
        if (memo[i][remaining] != -1) return memo[i][remaining];
        states++;
        if (states % 100000 == 0 && Clock::now() > limite) { stop = true; return 0; }  // AJOUT

        long long without = solve(i + 1, remaining);          // Option 1 : ne pas prendre
        long long with = 0;
        if (items[i].weight <= remaining)                     // Option 2 : prendre
            with = items[i].profit + solve(i + 1, remaining - items[i].weight);

        memo[i][remaining] = max(without, with);
        return memo[i][remaining];
    };

    long long maximumValue = solve(0, capacity);
    if (stop) return {0, {}, states};                         // AJOUT

    // Reconstruction des objets choisis
    vector<int> selected;
    int remaining = capacity;
    for (int i = 0; i < n; i++) {
        if (solve(i, remaining) > solve(i + 1, remaining)) {
            selected.push_back(items[i].index);
            remaining -= items[i].weight;
        }
    }
    return {maximumValue, selected, states};
}

// 2. BOTTOM-UP - TABULATION
Result knapsackBottomUp(const vector<Item>& items, int capacity) {
    int n = items.size();
    vector<long long> dp(capacity + 1, 0);
    vector<vector<bool>> decisions(n, vector<bool>(capacity + 1, false));  // pour la reconstruction

    for (int i = 0; i < n; i++) {
        if (Clock::now() > limite) { stop = true; return {0, {}, 0}; }     // AJOUT
        int weight = items[i].weight;
        int profit = items[i].profit;
        // capacite decroissante : evite de prendre un objet deux fois
        for (int c = capacity; c >= weight; c--) {
            long long candidate = profit + dp[c - weight];
            if (candidate > dp[c]) { dp[c] = candidate; decisions[i][c] = true; }
        }
    }
    long long maximumValue = dp[capacity];

    // Reconstruction des objets choisis
    vector<int> selected;
    int remaining = capacity;
    for (int i = n - 1; i >= 0; i--) {
        if (decisions[i][remaining]) {
            selected.push_back(items[i].index);
            remaining -= items[i].weight;
        }
    }
    reverse(selected.begin(), selected.end());
    return {maximumValue, selected, 0};
}
}

// =====================================================================
//  MEMBRE 3 : GLOUTON FRACTIONNAIRE  -- code du membre 3
// =====================================================================
struct ResultatFrac {
    double valeur = 0;          // valeur totale obtenue
    vector<int> objets;         // indices des objets pris (0 = premier objet)
    vector<double> fractions;   // fraction prise de chaque objet (1.0 = entier)
};

// strategie : 1 = plus grande valeur, 2 = plus petit poids, 3 = meilleur rapport valeur/poids
ResultatFrac glouton(const vector<int>& poids, const vector<int>& valeurs,
                     int W, int strategie)
{
    int n = poids.size();
    vector<int> ordre(n);
    for (int i = 0; i < n; i++) ordre[i] = i;

    sort(ordre.begin(), ordre.end(), [&](int a, int b) {
        if (strategie == 1) return valeurs[a] > valeurs[b];
        if (strategie == 2) return poids[a] < poids[b];
        return (double)valeurs[a] / poids[a] > (double)valeurs[b] / poids[b];
    });

    ResultatFrac res;
    double reste = W;
    for (int k = 0; k < n && reste > 0; k++) {
        int i = ordre[k];
        if (poids[i] <= reste) {                      // l'objet rentre en entier
            res.valeur += valeurs[i];
            reste -= poids[i];
            res.objets.push_back(i);
            res.fractions.push_back(1.0);
        } else {                                      // on prend seulement une partie
            double f = reste / poids[i];
            res.valeur += f * valeurs[i];
            res.objets.push_back(i);
            res.fractions.push_back(f);
            reste = 0;
        }
    }
    return res;
}

// =====================================================================
//  PARAMETRES
// =====================================================================
struct Params {
    double timeout = 10;     // secondes par execution (DFS, BFS, DP)
    int    reps    = 3;      // nombre d'executions dont on fait la moyenne du temps
    double memMo   = 1500;   // memoire max autorisee pour les tableaux de la DP (en Mo)
    double etatsM  = 40;     // limite du BFS en millions d'etats stockes
    int    k       = 3;      // experiences : nombre d'instances par famille
    double seuil   = 0.5;    // experiences : un algo n'est plus lance sur les tailles suivantes si au moins
                             // cette part des instances d'une taille font TIMEOUT (0 = jamais bloquer)
} P;

const vector<string> NOMS = {"DFS_recursif", "DFS_iteratif", "BFS",
                             "DP_topdown", "DP_bottomup",
                             "Glouton_valeur", "Glouton_poids", "Glouton_ratio"};
const int NB = 8;

// =====================================================================
//  LECTURE DU DATASET
// =====================================================================
struct Fichiers { fs::path inst, items; };

// Cherche dans le dossier (et ses sous-dossiers) tous les couples instances_nXXXX.csv / items_nXXXX.csv
map<int, Fichiers> scanner(const fs::path& dossier) {
    map<int, fs::path> I, T;
    try {
        for (auto& e : fs::recursive_directory_iterator(dossier, fs::directory_options::skip_permission_denied)) {
            if (!e.is_regular_file()) continue;
            string nom = e.path().filename().string();
            if (nom.size() < 12 || nom.substr(nom.size() - 4) != ".csv") continue;
            try {
                if (nom.rfind("instances_n", 0) == 0 && nom.size() > 15) I[stoi(nom.substr(11, nom.size() - 15))] = e.path();
                else if (nom.rfind("items_n", 0) == 0 && nom.size() > 11) T[stoi(nom.substr(7, nom.size() - 11))] = e.path();
            } catch (...) {}
        }
    } catch (...) {}
    map<int, Fichiers> R;
    for (auto& [n, p] : I) if (T.count(n)) R[n] = {p, T[n]};
    return R;
}

// decoupe rapide d'une ligne CSV (sans guillemets)
int champs(const string& s, string_view* f, int maxf) {
    size_t d = 0; int k = 0;
    while (k < maxf) {
        size_t p = s.find(',', d);
        if (p == string::npos) {
            size_t e = s.size();
            if (e > d && s[e - 1] == '\r') e--;
            f[k++] = string_view(s).substr(d, e - d);
            break;
        }
        f[k++] = string_view(s).substr(d, p - d);
        d = p + 1;
    }
    return k;
}
long long entier(string_view v) { long long x = 0; from_chars(v.data(), v.data() + v.size(), x); return x; }
int indice(const string& entete, const string& nom) {
    string_view f[16]; int m = champs(entete, f, 16);
    for (int i = 0; i < m; i++) if (f[i] == nom) return i;
    throw runtime_error("colonne introuvable : " + nom);
}

// liste des familles (ordre du fichier)
vector<string> familles(const Fichiers& F) {
    vector<string> R; ifstream a(F.inst); string l; getline(a, l);
    int iF = indice(l, "family");
    while (getline(a, l)) {
        string_view c[16]; int m = champs(l, c, 16);
        if (m <= iF) continue;
        string f(c[iF]);
        if (find(R.begin(), R.end(), f) == R.end()) R.push_back(f);
    }
    return R;
}

// Charge des instances :
//  - repCible == 0 : les k premieres instances de chaque famille
//  - repCible > 0  : l'instance (famCible, replicate = repCible)
vector<Instance> charger(const Fichiers& F, int k, const string& famCible = "", int repCible = 0) {
    vector<Instance> L; map<string, int> parFam; string l;
    ifstream a(F.inst); getline(a, l);
    int iId = indice(l, "instance_id"), iF = indice(l, "family"), iN = indice(l, "n"),
        iR = indice(l, "replicate"), iC = indice(l, "capacity");
    while (getline(a, l)) {
        string_view c[16]; int m = champs(l, c, 16);
        if (m <= max({iId, iF, iN, iR, iC})) continue;
        string fam(c[iF]);
        bool prendre = repCible > 0 ? (fam == famCible && entier(c[iR]) == repCible)
                                    : (parFam[fam]++ < k);
        if (!prendre) continue;
        Instance I; I.id = string(c[iId]); I.fam = fam; I.n = entier(c[iN]); I.cap = entier(c[iC]);
        I.w.assign(I.n, 0); I.p.assign(I.n, 0);
        L.push_back(move(I));
    }
    unordered_map<string_view, int> pos;               // L ne change plus : les string_view restent valides
    for (int i = 0; i < (int)L.size(); i++) pos[L[i].id] = i;
    long long attendu = 0; for (auto& I : L) attendu += I.n;

    ifstream b(F.items); getline(b, l);
    int jId = indice(l, "instance_id"), jI = indice(l, "item_index"),
        jW = indice(l, "weight"), jP = indice(l, "profit");
    long long lu = 0;
    while (lu < attendu && getline(b, l)) {
        string_view c[16]; int m = champs(l, c, 16);
        if (m <= max({jId, jI, jW, jP})) continue;
        auto it = pos.find(c[jId]);
        if (it == pos.end()) continue;
        Instance& I = L[it->second];
        int idx = entier(c[jI]) - 1;
        if (idx < 0 || idx >= I.n) continue;
        I.w[idx] = entier(c[jW]); I.p[idx] = entier(c[jP]); lu++;
    }
    return L;
}

// =====================================================================
//  EXECUTION D'UN ALGORITHME SUR UNE INSTANCE
// =====================================================================
struct Un {                       // resultat d'UNE execution
    string statut = "OK";         // OK, TIMEOUT, MEMOIRE
    double temps = 0;             // secondes
    double valeur = 0;
    vector<int> objets;           // numeros 1..n
    vector<double> fractions;     // seulement pour le glouton
    double memKo = -1;            // memoire estimee (Ko), -1 = inconnue
    string note;
};

Un lancerUne(int algo, const Instance& I) {
    Un r; int n = I.n, W = I.cap;
    auto fin = [&](Clock::time_point t0) { r.temps = chrono::duration<double>(Clock::now() - t0).count(); };
    auto delai = chrono::milliseconds((long long)(P.timeout * 1000));

    if (algo == 0 || algo == 1) {                                  // ---- DFS
        dfs::preparer(I);
        auto t0 = Clock::now(); dfs::limite = t0 + delai;
        if (algo == 0) dfs::dfsRec(0, 0, 0); else dfs::dfsIte();
        fin(t0);
        if (dfs::stopFlag) { r.statut = "TIMEOUT"; return r; }
        r.valeur = dfs::best; r.objets = dfs::bestObj;
        // estimation : DFS rec = vecteur des objets pris ; DFS ite = pile (borne haute)
        r.memKo = algo == 0 ? (n + 1) * sizeof(int) / 1024.0
                            : dfs::picPile * (sizeof(dfs::Noeud) + n * sizeof(int)) / 1024.0;
    } else if (algo == 2) {                                        // ---- BFS
        bfs::preparer(I);
        if (n > 64) { r.statut = "MEMOIRE"; r.note = "BFS limite a n <= 64 (masque de 64 bits)"; return r; }
        auto t0 = Clock::now(); bfs::limite = t0 + delai; bfs::maxEtats = (size_t)(P.etatsM * 1e6);
        bfs::bfs();
        fin(t0);
        if (bfs::stopFlag) { r.statut = "TIMEOUT"; return r; }
        if (bfs::memFlag)  { r.statut = "MEMOIRE"; r.note = "limite de " + to_string((long long)P.etatsM) + " M etats depassee"; return r; }
        r.valeur = bfs::best; r.objets = bfs::bestObj;
        r.memKo = bfs::pic * sizeof(bfs::Etat) / 1024.0;
    } else if (algo == 3 || algo == 4) {                           // ---- Programmation dynamique
        double octets = algo == 3 ? (n + 1.0) * (W + 1.0) * 8
                                  : (W + 1.0) * 8 + n * (W + 1.0) / 8;   // estimation, comme le membre 2
        r.memKo = octets / 1024.0;
        if (octets > P.memMo * 1e6) {
            r.statut = "MEMOIRE";
            r.note = "tableaux estimes a " + to_string((long long)(octets / 1e6)) + " Mo (limite " + to_string((long long)P.memMo) + " Mo)";
            return r;
        }
        vector<dp::Item> items(n);
        for (int i = 0; i < n; i++) items[i] = {i + 1, I.w[i], I.p[i]};
        dp::stop = false;
        auto t0 = Clock::now(); dp::limite = t0 + delai;
        dp::Result res = algo == 3 ? dp::knapsackTopDown(items, W) : dp::knapsackBottomUp(items, W);
        fin(t0);
        if (dp::stop) { r.statut = "TIMEOUT"; r.memKo = -1; return r; }
        r.valeur = res.value; r.objets = res.selected;
    } else {                                                       // ---- Glouton (strategie 1, 2 ou 3)
        auto t0 = Clock::now();
        ResultatFrac g = glouton(I.w, I.p, W, algo - 4);
        fin(t0);
        r.valeur = g.valeur; r.fractions = g.fractions;
        for (int x : g.objets) r.objets.push_back(x + 1);
        r.memKo = n * sizeof(int) / 1024.0;
    }
    return r;
}

// Verifie la solution : capacite respectee et valeur recalculee = valeur annoncee
string verifier(const Instance& I, const Un& u, bool frac) {
    double pt = 0, vt = 0; vector<char> vu(I.n + 1, 0);
    for (size_t k = 0; k < u.objets.size(); k++) {
        int x = u.objets[k];
        if (x < 1 || x > I.n || vu[x]) return "NON";
        vu[x] = 1;
        double f = frac ? u.fractions[k] : 1.0;
        pt += f * I.w[x - 1]; vt += f * I.p[x - 1];
    }
    bool ok = pt <= I.cap * (1 + 1e-9) + 1e-9 && fabs(vt - u.valeur) <= 1e-6 * max(1.0, fabs(u.valeur));
    return ok ? "OUI" : "NON";
}

// Execute plusieurs fois et fait la moyenne des temps
Un executer(int algo, const Instance& I, int reps, string& verif) {
    Un u; double somme = 0;
    for (int r = 0; r < reps; r++) {
        u = lancerUne(algo, I);
        if (u.statut != "OK") break;
        somme += u.temps;
    }
    if (u.statut == "OK") { u.temps = somme / reps; verif = verifier(I, u, algo >= 5); }
    else verif = "";
    return u;
}

// =====================================================================
//  ENTREES CLAVIER
// =====================================================================
double lireNombre(const string& q, double defaut) {
    cout << q << " [" << defaut << "] : "; string s; getline(cin, s);
    if (s.empty()) return defaut;
    try { return stod(s); } catch (...) { return defaut; }
}
string lireTexte(const string& q) { cout << q; string s; getline(cin, s); return s; }

// =====================================================================
//  MODE 1 : DEMONSTRATION
// =====================================================================
void afficher(int algo, const Instance& I, Un& u, const string& verif) {
    cout << left << setw(15) << NOMS[algo] << ": ";
    if (u.statut == "TIMEOUT") { cout << "TIMEOUT (> " << P.timeout << " s)\n"; return; }
    if (u.statut == "MEMOIRE") { cout << "LIMITE MEMOIRE : " << u.note << "\n"; return; }
    bool frac = algo >= 5; double pt = 0;
    for (size_t k = 0; k < u.objets.size(); k++) pt += (frac ? u.fractions[k] : 1.0) * I.w[u.objets[k] - 1];
    cout << fixed << setprecision(frac ? 2 : 0)
         << "valeur=" << u.valeur << "  poids=" << pt << "/" << I.cap << defaultfloat
         << "  temps=" << fixed << setprecision(6) << u.temps * 1000 << defaultfloat << " ms"
         << "  verification=" << verif;
    if (u.memKo >= 0) cout << "  memoire~" << (long long)u.memKo << " Ko";
    cout << "\n   objets (numero:valeur" << (frac ? "xfraction" : "") << ") : ";
    size_t maxAff = 40;
    for (size_t k = 0; k < u.objets.size() && k < maxAff; k++) {
        cout << u.objets[k] << ":" << I.p[u.objets[k] - 1];
        if (frac && u.fractions[k] < 1) cout << "x" << setprecision(4) << u.fractions[k] << setprecision(6);
        cout << " ";
    }
    if (u.objets.size() > maxAff) cout << "... (" << u.objets.size() << " objets au total)";
    cout << "\n";
}

void demonstration(const map<int, Fichiers>& T) {
    cout << "\nAlgorithmes :\n";
    for (int i = 0; i < NB; i++) cout << "  " << i + 1 << ". " << NOMS[i] << "\n";
    cout << "  9. tous les algorithmes\n";
    int a = (int)lireNombre("Algorithme", 9);
    cout << "Tailles disponibles :"; for (auto& [n, f] : T) cout << " " << n; cout << "\n";
    int n = (int)lireNombre("Taille n", T.begin()->first);
    if (!T.count(n)) { cout << "Taille inconnue.\n"; return; }
    vector<string> fam = familles(T.at(n));
    for (size_t i = 0; i < fam.size(); i++) cout << "  " << i + 1 << ". " << fam[i] << "\n";
    int f = (int)lireNombre("Famille", 1);
    if (f < 1 || f > (int)fam.size()) { cout << "Famille inconnue.\n"; return; }
    int rep = (int)lireNombre("Numero de l'instance dans la famille (1 a 100)", 1);
    vector<Instance> L = charger(T.at(n), 0, fam[f - 1], rep);
    if (L.empty()) { cout << "Instance introuvable.\n"; return; }
    const Instance& I = L[0];
    cout << "\n=== " << I.id << " [" << I.fam << "]  n=" << I.n << "  W=" << I.cap << " ===\n";
    for (int i = 0; i < NB; i++) {
        if (a != 9 && a != i + 1) continue;
        string verif; Un u = executer(i, I, 1, verif);
        afficher(i, I, u, verif);
    }
}

// =====================================================================
//  MODE 2 : EXPERIENCES  ->  resultats_detail.csv et resume.csv
// =====================================================================
struct Resume { int nb = 0, ok = 0, to = 0, mem = 0, nl = 0; double sT = 0, sM = 0; int nM = 0; };

void ecrireResume(const map<pair<int, int>, Resume>& R) {
    ofstream o("resume.csv");
    o << "algo,n,nb_instances,nb_OK,nb_TIMEOUT,nb_MEMOIRE,nb_NON_LANCE,temps_moyen_ms,memoire_moyenne_ko\n";
    for (auto& [cle, r] : R) {
        o << NOMS[cle.first] << "," << cle.second << "," << r.nb << "," << r.ok << "," << r.to << ","
          << r.mem << "," << r.nl << ",";
        if (r.ok) o << fixed << setprecision(6) << r.sT / r.ok * 1000;
        o << ",";
        if (r.nM) o << fixed << setprecision(1) << r.sM / r.nM;
        o << "\n";
    }
}

void experiences(const map<int, Fichiers>& T) {
    cout << "Tailles disponibles :"; for (auto& [n, f] : T) cout << " " << n; cout << "\n";
    string s = lireTexte("Tailles a tester (ex: 10 20 30), ou Entree pour toutes : ");
    vector<int> tailles; { stringstream ss(s); int x; while (ss >> x) if (T.count(x)) tailles.push_back(x); }
    if (tailles.empty()) for (auto& [n, f] : T) tailles.push_back(n);
    sort(tailles.begin(), tailles.end());

    cout << "\nParametres : " << P.k << " instances par famille, timeout " << P.timeout << " s, "
         << P.reps << " executions par mesure, memoire DP max " << P.memMo << " Mo.\n";

    ofstream det("resultats_detail.csv");
    det << "algo,instance_id,family,n,capacity,statut,temps_ms,valeur,nb_objets,memoire_ko,verification\n";
    map<pair<int, int>, Resume> R;
    vector<bool> bloque(NB, false);

    for (int n : tailles) {
        cout << "\n--- n = " << n << " : chargement..." << flush;
        vector<Instance> L = charger(T.at(n), P.k);
        cout << " " << L.size() << " instances\n";
        vector<int> nbTO(NB, 0);

        for (size_t idx = 0; idx < L.size(); idx++) {
            const Instance& I = L[idx];
            cout << "  [" << idx + 1 << "/" << L.size() << "] " << I.id << " " << I.fam << flush;
            for (int a = 0; a < NB; a++) {
                Resume& r = R[{a, n}]; r.nb++;
                string statut, verif; Un u;
                if (bloque[a]) { statut = "NON_LANCE"; r.nl++; }
                else {
                    u = executer(a, I, P.reps, verif); statut = u.statut;
                    if (statut == "OK") { r.ok++; r.sT += u.temps; }
                    else if (statut == "TIMEOUT") { r.to++; nbTO[a]++; }
                    else r.mem++;
                    if ((statut == "OK" || statut == "MEMOIRE") && u.memKo >= 0 && statut == "OK") { r.sM += u.memKo; r.nM++; }
                }
                det << NOMS[a] << "," << I.id << "," << I.fam << "," << n << "," << I.cap << "," << statut << ",";
                if (statut == "OK") det << fixed << setprecision(6) << u.temps * 1000 << defaultfloat;
                det << ",";
                if (statut == "OK") det << fixed << setprecision(4) << u.valeur << defaultfloat;
                det << ",";
                if (statut == "OK") det << u.objets.size();
                det << ",";
                if (u.memKo >= 0 && (statut == "OK" || statut == "MEMOIRE")) det << fixed << setprecision(1) << u.memKo << defaultfloat;
                det << "," << verif << "\n";
            }
            det.flush();
            cout << " ok\n";
        }
        if (P.seuil > 0)
            for (int a = 0; a < NB; a++)
                if (!bloque[a] && !L.empty() && nbTO[a] >= P.seuil * L.size()) {
                    bloque[a] = true;
                    cout << "  >> " << NOMS[a] << " : TIMEOUT sur " << nbTO[a] << "/" << L.size()
                         << " instances de n=" << n << " -> statut NON_LANCE pour les tailles suivantes\n";
                }
        ecrireResume(R);
    }
    det.close();
    cout << "\nTermine. Fichiers ecrits dans le dossier courant : resultats_detail.csv et resume.csv\n";
}

// =====================================================================
//  PARAMETRES + MENU
// =====================================================================
void parametres() {
    P.timeout = lireNombre("Timeout par execution (secondes)", P.timeout);
    P.reps    = (int)lireNombre("Nombre d'executions pour la moyenne des temps", P.reps);
    P.k       = (int)lireNombre("Instances par famille pour les experiences", P.k);
    P.memMo   = lireNombre("Memoire max des tableaux de la DP (Mo)", P.memMo);
    P.etatsM  = lireNombre("Limite du BFS (millions d'etats)", P.etatsM);
    P.seuil   = lireNombre("Seuil de blocage : part de TIMEOUT (0 a 1) au-dela de laquelle un algo n'est plus lance (0 = jamais)", P.seuil);
    if (P.reps < 1) P.reps = 1;
    if (P.k < 1) P.k = 1;
}

int main(int argc, char** argv) {
    fs::path dossier = argc > 1 ? argv[1] : (fs::exists("dataset") ? "dataset" : ".");
    map<int, Fichiers> T = scanner(dossier);
    if (T.empty()) {
        cerr << "Aucun fichier instances_nXXXX.csv / items_nXXXX.csv trouve dans " << dossier << "\n"
             << "Usage : " << argv[0] << " dossier_du_dataset\n";
        return 1;
    }
    cout << "Dataset : " << dossier << " (" << T.size() << " tailles : ";
    for (auto& [n, f] : T) cout << n << " ";
    cout << ")\n";

    while (true) {
        cout << "\n===== KNAPSACK =====\n 1. Demonstration (un algorithme sur une instance)\n"
                " 2. Experiences (ecrit resultats_detail.csv et resume.csv)\n"
                " 3. Parametres\n 4. Quitter\n";
        int c = (int)lireNombre("Choix", 1);
        try {
            if (c == 1) demonstration(T);
            else if (c == 2) experiences(T);
            else if (c == 3) parametres();
            else if (c == 4) break;
        } catch (const exception& e) { cerr << "Erreur : " << e.what() << "\n"; }
        if (!cin) break;
    }
    return 0;
}
