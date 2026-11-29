// ============================================================
//  Knapsack 0/1 - DFS (recursif + iteratif)
//  Compiler : g++ -O2 -o knapsack_dfs knapsack_dfs.cpp
//  Lancer   : ./knapsack_dfs instances_n0010.csv items_n0010.csv 2 10
//             (2 = instances par famille, 10 = timeout en secondes)
// ============================================================
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <iomanip>
using namespace std;

// ---------- Donnees du probleme ----------
int n, W;                    // n objets, capacite W
vector<int> poids, profit;   // poids[i], profit[i] de l'objet i

// ---------- Meilleure solution trouvee ----------
int meilleureValeur;
vector<int> meilleursObjets; // numeros des objets (a partir de 1)

// ---------- Timeout ----------
chrono::steady_clock::time_point limite;
bool stop = false;
long long compteur = 0;
void verifierTemps() {
    compteur++;
    if (compteur % 100000 == 0 && chrono::steady_clock::now() > limite) stop = true;
}

// =====================================================================
//  DFS RECURSIF
//  i = objet a decider ; p = poids deja pris ; v = valeur deja prise
//  objets = liste des objets pris jusqu'ici
// =====================================================================
vector<int> objets;

void dfsRecursif(int i, int p, int v) {
    verifierTemps();
    if (stop) return;

    if (i == n) {                          // plus d'objet : on a une solution
        if (v > meilleureValeur) {
            meilleureValeur = v;
            meilleursObjets = objets;
        }
        return;
    }

    // Choix 1 : PRENDRE l'objet i (si ca rentre)
    if (p + poids[i] <= W) {
        objets.push_back(i + 1);
        dfsRecursif(i + 1, p + poids[i], v + profit[i]);
        objets.pop_back();                 // on annule (backtracking)
    }
    // Choix 2 : NE PAS PRENDRE l'objet i
    dfsRecursif(i + 1, p, v);
}

// =====================================================================
//  DFS ITERATIF : meme chose, mais avec une pile (stack) a la place
//  de la recursion. Chaque element de la pile = un "noeud" de l'arbre.
// =====================================================================
struct Noeud {
    int i;              // prochain objet a decider
    int p, v;           // poids et valeur actuels
    vector<int> objets; // objets pris pour arriver a ce noeud
};

void dfsIteratif() {
    vector<Noeud> pile;
    pile.push_back({0, 0, 0, {}});         // racine : rien decide

    while (!pile.empty()) {
        verifierTemps();
        if (stop) return;

        Noeud noeud = pile.back();         // on prend le dernier noeud ajoute
        pile.pop_back();

        if (noeud.i == n) {                // solution complete
            if (noeud.v > meilleureValeur) {
                meilleureValeur = noeud.v;
                meilleursObjets = noeud.objets;
            }
            continue;
        }

        // Choix 2 : NE PAS PRENDRE (empile d'abord => traite en dernier)
        pile.push_back({noeud.i + 1, noeud.p, noeud.v, noeud.objets});

        // Choix 1 : PRENDRE (empile ensuite => traite en premier)
        if (noeud.p + poids[noeud.i] <= W) {
            vector<int> avec = noeud.objets;
            avec.push_back(noeud.i + 1);
            pile.push_back({noeud.i + 1, noeud.p + poids[noeud.i],
                            noeud.v + profit[noeud.i], avec});
        }
    }
}

// =====================================================================
//  Lecture des fichiers CSV
// =====================================================================
vector<string> decouper(string ligne) {
    if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
    vector<string> champs;
    stringstream ss(ligne);
    string c;
    while (getline(ss, c, ',')) champs.push_back(c);
    return champs;
}

struct Instance {
    string id, famille;
    int capacite;
    vector<int> poids, profit;
};

// Lit les k premieres instances de CHAQUE famille (choix fixe, reproductible)
vector<Instance> lireInstances(string fichInst, string fichItems, int k) {
    vector<Instance> liste;
    map<string, int> position;      // id -> place dans 'liste'
    map<string, int> parFamille;    // famille -> nb d'instances deja prises
    string ligne;

    ifstream f1(fichInst);          // instance_id,family,n,replicate,capacity
    getline(f1, ligne);
    while (getline(f1, ligne)) {
        vector<string> c = decouper(ligne);
        if (c.size() < 5) continue;
        if (parFamille[c[1]] >= k) continue;   // on a deja k instances de cette famille
        parFamille[c[1]]++;
        Instance inst;
        inst.id = c[0];
        inst.famille = c[1];
        inst.capacite = stoi(c[4]);
        position[inst.id] = liste.size();
        liste.push_back(inst);
    }

    string dernierId = liste.empty() ? "" : liste.back().id;
    ifstream f2(fichItems);         // instance_id,item_index,weight,profit
    getline(f2, ligne);
    while (getline(f2, ligne)) {
        vector<string> c = decouper(ligne);
        if (c.size() < 4) continue;
        if (c[0] > dernierId) break;           // on a depasse la derniere instance choisie
        if (position.count(c[0]) == 0) continue;
        liste[position[c[0]]].poids.push_back(stoi(c[2]));
        liste[position[c[0]]].profit.push_back(stoi(c[3]));
    }
    return liste;
}

// =====================================================================
//  Execution d'un algorithme + affichage des resultats
// =====================================================================
struct Resultat {
    bool ok;                 // false = TIMEOUT
    int valeur, poidsTotal;
    double tempsS;   // temps en secondes
    vector<int> objets;
};

// Lance le DFS (recursif ou iteratif) sur l'instance courante et chronometre
Resultat executer(bool recursif, double timeout) {
    meilleureValeur = 0; meilleursObjets.clear(); objets.clear();
    stop = false; compteur = 0;
    auto debut = chrono::steady_clock::now();
    limite = debut + chrono::milliseconds((long long)(timeout * 1000));
    if (recursif) dfsRecursif(0, 0, 0); else dfsIteratif();

    Resultat r;
    r.tempsS = chrono::duration<double>(chrono::steady_clock::now() - debut).count();
    r.ok = !stop;
    r.valeur = meilleureValeur;
    r.objets = meilleursObjets;
    r.poidsTotal = 0;
    for (int x : r.objets) r.poidsTotal += poids[x - 1];
    return r;
}

// Une ligne du tableau : Algorithme | Statut | Valeur | Poids | Temps
void ligneTableau(string nom, const Resultat& r, double timeout) {
    cout << "  " << left << setw(11) << nom;
    if (!r.ok) {
        cout << setw(10) << "TIMEOUT" << setw(9) << "-" << setw(16) << "-"
             << "> " << timeout << " s\n";
        return;
    }
    string poidsTxt = to_string(r.poidsTotal) + "/" + to_string(W);
    cout << setw(10) << "OK" << setw(9) << r.valeur << setw(16) << poidsTxt
         << fixed << setprecision(6) << r.tempsS << " s\n";
    cout.unsetf(ios::fixed);
}

// Liste de TOUS les objets choisis, sous la forme numero:valeur
void ligneObjets(string nom, const Resultat& r) {
    if (!r.ok) return;
    cout << "  Objets choisis (" << nom << ") numero:valeur : ";
    for (int x : r.objets)
        cout << x << ":" << profit[x - 1] << "  ";
    cout << "\n";
}

// =====================================================================
//  Programme principal
// =====================================================================
int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage: " << argv[0] << " instances.csv items.csv [k_par_famille] [timeout_sec]\n";
        return 1;
    }
    int k = 1;
    double timeout = 10.0;
    try {
        if (argc > 3) k = stoi(argv[3]);
        if (argc > 4) timeout = stod(argv[4]);
    } catch (...) {
        cout << "Erreur : k_par_famille et timeout_sec doivent etre des nombres (ex: 2 10)\n";
        return 1;
    }

    vector<Instance> instances = lireInstances(argv[1], argv[2], k);
    if (instances.empty()) {
        cout << "Aucune instance lue : verifie le chemin des fichiers CSV.\n";
        return 1;
    }

    for (Instance& inst : instances) {
        n = inst.poids.size();  W = inst.capacite;
        poids = inst.poids;     profit = inst.profit;

        cout << "\n==========================================================================\n";
        cout << " Instance " << inst.id << " | famille : " << inst.famille
             << " | n = " << n << " | W = " << W << "\n";
        cout << "--------------------------------------------------------------------------\n";
        cout << "  " << left << setw(11) << "Algorithme" << setw(10) << "Statut"
             << setw(9) << "Valeur" << setw(16) << "Poids" << "Temps\n";

        Resultat rec = executer(true, timeout);
        Resultat ite = executer(false, timeout);
        ligneTableau("Recursif", rec, timeout);
        ligneTableau("Iteratif", ite, timeout);

        if (rec.ok && ite.ok)
            cout << "  Meme valeur optimale : " << (rec.valeur == ite.valeur ? "OUI" : "NON") << "\n";
        if (rec.ok && ite.ok && rec.objets == ite.objets)
            ligneObjets("Les deux", rec);          // meme solution : on l'affiche une seule fois
        else { ligneObjets("Recursif", rec); ligneObjets("Iteratif", ite); }
    }

    return 0;
}