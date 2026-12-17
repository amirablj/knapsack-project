

#include <vector>
#include <algorithm>   
using namespace std;


struct ResultatFrac {
    double valeur = 0;          
    vector<int> objets;         
    vector<double> fractions;   
};

ResultatFrac glouton(const vector<int>& poids, const vector<int>& valeurs,
                            int W, int strategie)
{
    int n = poids.size();                 

    vector<int> ordre(n);
    for (int i = 0; i < n; i++)
        ordre[i] = i;

    
    sort(ordre.begin(), ordre.end(), [&](int a, int b) {
        if (strategie == 1)                       
            return valeurs[a] > valeurs[b];
        if (strategie == 2)                       
            return poids[a] < poids[b];
        return (double)valeurs[a] / poids[a] > (double)valeurs[b] / poids[b];
    });

    ResultatFrac res;
    double reste = W;              

    for (int k = 0; k < n && reste > 0; k++) {   
        int i = ordre[k];                        

        if (poids[i] <= reste) {
            
            res.valeur += valeurs[i];
            reste -= poids[i];
            res.objets.push_back(i);
            res.fractions.push_back(1.0);
        } else {
        
            double f = reste / poids[i];
            res.valeur += f * valeurs[i];
            res.objets.push_back(i);
            res.fractions.push_back(f);
            reste = 0;                           
        }
    }
    return res;
}

