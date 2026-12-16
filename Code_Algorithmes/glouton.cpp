// ============================================================
//  Sac a dos FRACTIONNAIRE - 3 strategies gloutonnes
//  Strategie 1 : plus grande valeur d'abord
//  Strategie 2 : plus petit poids d'abord
//  Strategie 3 : meilleur rapport valeur/poids d'abord
//  (pas de main : il sera dans le menu principal)
// ============================================================

#include <vector>
#include <algorithm>   // pour sort
using namespace std;

// Ce que l'algorithme renvoie : la valeur ET la solution
struct ResultatFrac {
    double valeur = 0;          // valeur totale obtenue
    vector<int> objets;         // indices des objets pris (0 = premier objet)
    vector<double> fractions;   // fraction prise de chaque objet (1.0 = entier)
};

// L'algorithme recoit les donnees en parametres : il ne lit aucun fichier.
//   poids[i]   = poids de l'objet i
//   valeurs[i] = valeur de l'objet i
//   W          = capacite du sac
//   strategie  = 1, 2 ou 3 (voir en haut)
ResultatFrac glouton(const vector<int>& poids, const vector<int>& valeurs,
                            int W, int strategie)
{
    int n = poids.size();                 // nombre d'objets

    // ETAPE 1 : liste des indices 0, 1, 2, ..., n-1
    vector<int> ordre(n);
    for (int i = 0; i < n; i++)
        ordre[i] = i;

    // ETAPE 2 : tri des indices selon la strategie choisie
    sort(ordre.begin(), ordre.end(), [&](int a, int b) {
        if (strategie == 1)                       // plus grande valeur d'abord
            return valeurs[a] > valeurs[b];
        if (strategie == 2)                       // plus petit poids d'abord
            return poids[a] < poids[b];
        // strategie 3 : meilleur rapport valeur/poids d'abord
        return (double)valeurs[a] / poids[a] > (double)valeurs[b] / poids[b];
    });

    // ETAPE 3 : remplissage du sac dans cet ordre
    ResultatFrac res;
    double reste = W;              // place qu'il reste dans le sac

    for (int k = 0; k < n && reste > 0; k++) {   // stop si le sac est plein
        int i = ordre[k];                        // objet a regarder

        if (poids[i] <= reste) {
            // l'objet rentre en entier : on le prend en entier
            res.valeur += valeurs[i];
            reste -= poids[i];
            res.objets.push_back(i);
            res.fractions.push_back(1.0);
        } else {
            // l'objet ne rentre pas en entier : on prend une partie
            double f = reste / poids[i];
            res.valeur += f * valeurs[i];
            res.objets.push_back(i);
            res.fractions.push_back(f);
            reste = 0;                           // le sac est plein
        }
    }
    return res;
}

