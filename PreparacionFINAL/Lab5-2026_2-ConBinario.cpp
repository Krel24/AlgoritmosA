#include <iostream>
#include <vector>
#include <map>
#include <ctime>
#include <cmath>
#include <algorithm>
#define ITERACIONES 1000
#define NUMIND 20
#define TSELECCION 0.3
#define PCASAMIENTO 0.5
#define TMUTACION 0.3
#define RAM_MAX 64
#define CPU_MAX 32
#define N 3
#define M 2

using namespace  std;

int sumar (vector<int> ind, int *paq) {
    int suma = 0;
    for (int i = 0; i < ind.size(); i++) {
        if (ind[i] == 1) {
            suma += paq[i];
        }
    }
    return suma;
}

bool aberracion(vector<int>ind,int m,int *RAM, int c, int *CPU, int *criticos,int incompatibles[N][M]) {
    //verifica la RAM
    if (sumar(ind,RAM)>m) return true;
    //verifica el CPU
    if (sumar(ind,CPU)>c) return true;

    int contador = 0;
    //verifica que al menos 2 criticos esten activos
    for (int i = 0; i < ind.size(); i++) {
        if (ind[i] == 1 and criticos[i] == 1) {
            contador++;
        }
    }
    if (contador < 2 ) return true;

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < ind.size(); j++) {
            if (j + 1 == incompatibles[i][0] and ind [j] == 1){
                for (int k = 0; k < ind.size(); k++)
                    if (k + 1 == incompatibles[i][1] and ind [k] == 1) return true;
            }
        }
    }
    // //verificar incompatibles
    // for (int i = 0; i < ind.size(); i++) {
    //     if (i + 1 == 2 and ind[i] == 1 ) {
    //         for (int j = 0; j < ind.size(); j++)
    //             if (i + 1 == 5 and ind[i] == 1) return true;
    //     }
    //     if (i + 1 == 3 and ind[i] == 1 ) {
    //         for (int j = 0; j < ind.size(); j++)
    //             if (i + 1 == 8 and ind[i] == 1) return true;
    //     }
    //     if (i + 1 == 6 and ind[i] == 1 ) {
    //         for (int j = 0; j < ind.size(); j++)
    //             if (i + 1 == 10 and ind[i] == 1) return true;
    //     }
    // }
    return false;
}


void generapoblacion(vector<vector<int>> &poblacion,int *RAM,int n,int m, int *CPU, int c, int *criticos,int incompatibles[N][M]) {
    int cont=0;
    srand(time(NULL));
    while (cont<NUMIND) {
        vector<int> individuo;
        // aqui también cambiar
        for (int i=0; i<n; i++)
            individuo.push_back(rand()%2);
        if (!aberracion(individuo,m,RAM,c,CPU,criticos,incompatibles)) {
            poblacion.push_back(individuo);
            cont++;
        }
    }
}

int calculafitness(vector<int>cromo,int *paq) {
    int sumap=0;
    for(int i=0;i<cromo.size();i++) {
        sumap+=cromo[i]*paq[i];
    }
    return sumap;
}

void calculasupervivencia(vector<vector<int>>poblacion, vector<int> &supervivencia,int *RAM,int n,int m, int *CPU, int c, int *valor){
    int sumafitness=0;

    for(int i=0;i<poblacion.size();i++)
        sumafitness+=calculafitness(poblacion[i],valor);
    for (int i=0;i<poblacion.size();i++) {
        int superfit;
        superfit=round(100*(double)calculafitness(poblacion[i],valor)/sumafitness);
        supervivencia.push_back(superfit);
    }
}

void cargaruleta(vector<int >supervivencia,int *ruleta) {
    // Ruleta de 100 posiciones: cada individuo ocupa tantas casillas como su % de supervivencia.
    // Se inicializan TODAS las posiciones con -1 y se controla que cont no pase de 100
    // (el redondeo de los porcentajes puede sumar mas de 100).
    for (int i=0;i<100;i++) ruleta[i]=-1;
    int cont=0;
    for (int i=0;i<supervivencia.size();i++)
        for (int j=0;j<supervivencia[i] and cont<100;j++) {
            ruleta[cont++]=i;
        }
}

void seleccion(vector<vector<int>>poblacion,vector<vector<int>> &selec,int *RAM,int n,int m, int *CPU, int c, int *valor) {
    int ruleta[100];
    for (int i=0;i<100;i++) ruleta[i]=-1;   // {-1} solo inicializaba la posicion 0
    vector<int>supervivencia;
    calculasupervivencia(poblacion,supervivencia,RAM,n,m,CPU,c,valor);
    cargaruleta(supervivencia,ruleta);
    int npadres=round(poblacion.size()*TSELECCION);
    while (selec.size()<npadres) {
        int ticket=rand()%100;
        if (ruleta[ticket]!=-1)
            selec.push_back(poblacion[ruleta[ticket]]);
    }

}
void creahijo(vector<int>padre,vector<int>madre,
    vector<int>&hijo) {
    int posi=round(padre.size()*PCASAMIENTO);

    for (int i=0;i<posi;i++)
        hijo.push_back(padre[i]);
    for (int i=posi;i<madre.size();i++)
        hijo.push_back(madre[i]);
}

void casamiento(vector<vector<int>>&poblacion,vector<vector<int>> &selec,int *RAM,int n,int m, int *CPU, int c, int *criticos,int incompatibles[N][M]) {

    for(int i=0;i<selec.size();i++)
        for(int j=0;j<selec.size();j++) {
            if (i!=j) {
                vector<int>hijo;
                creahijo(selec[i],selec[j],hijo);
                if (!aberracion(hijo,m,RAM,c,CPU,criticos,incompatibles))
                    poblacion.push_back(hijo);
            }
        }
}

int decimal(vector<int>ind) {
    int num=0;
    for (int i=0;i<ind.size();i++)
        num+=ind[i]*pow(2,i);
    return num;
}

void mataclon(vector<vector<int>> &poblacion) {
    map<int,vector<int>> indunicos;

    for(int i=0;i<poblacion.size();i++) {
        int dec=decimal(poblacion[i]);
        indunicos[dec]=poblacion[i];
    }
    poblacion.clear();
    for(map<int,vector<int>>::iterator it=indunicos.begin();it!=indunicos.end();it++) {
        poblacion.push_back(it->second);
    }
}

void mutacion(vector<vector<int>> &poblacion,vector<vector<int>> &selec,int *RAM,int n,int m, int *CPU, int c, int *criticos,int incompatibles[N][M]) {
    int nmutaciones=round(selec[0].size()*TMUTACION);
    for (int i=0;i<selec.size();i++) {
        int cont=0;
        while (cont<nmutaciones) {
            int gen=rand()%selec[i].size();
            //aqui hay que cambiar si son numeros enteros
            if (selec[i][gen]==0) selec[i][gen]=1;
            else selec[i][gen]=0;
            cont++;
        }
        if (!aberracion(selec[i],m,RAM,c,CPU,criticos,incompatibles))
            poblacion.push_back(selec[i]);
    }
}

void muestrapoblacion(vector<vector<int>>poblacion,int *paq) {
    for(int i=0;i<poblacion.size();i++) {
        for(int j=0;j<poblacion[i].size();j++) {
            cout<<poblacion[i][j]<<" ";
        }
        cout<<" fo="<< calculafitness(poblacion[i],paq)<<endl;
    }
}

void inversion(vector<vector<int>> &poblacion,vector<vector<int>> &selec,int *RAM,int n,int m, int *CPU, int c, int *criticos,int incompatibles[N][M]) {

    for (int i=0;i<selec.size();i++) {
        for (int j=0;j<selec[i].size();j++) {
            //cambiar para numeros enteros
            if (selec[i][j]==0) selec[i][j]=1;
            else selec[i][j]=0;
        }
        if (!aberracion(selec[i],m,RAM,c,CPU,criticos,incompatibles))
            poblacion.push_back(selec[i]);
    }
}

void regenerapoblacion(vector<vector<int>> &poblacion,
        int *valor){
    mataclon(poblacion);
    // se evita emplear variables globales
    sort(poblacion.begin(), poblacion.end(),
         [valor](const vector<int>& a, const vector<int>& b) {
            int suma=0, sumb=0;
            for(int i=0;i<a.size();i++)
                suma += calculafitness(a, valor);
            for(int i=0;i<b.size();i++)
                sumb += calculafitness(b, valor);

            return suma > sumb;
         });
    if (poblacion.size()>NUMIND)
        poblacion.erase(poblacion.begin()+NUMIND,poblacion.end());

}

void muestramejor(vector<vector<int>> poblacion, int *paq, int *RAM, int *CPU, int *criticos) {
    // Primero se identifica el individuo de mayor fitness y luego se imprime
    int mejor=0;
    for(int i=0;i<poblacion.size();i++)
        if(calculafitness(poblacion[mejor],paq)<calculafitness(poblacion[i],paq))
            mejor=i;
    int ramUsada = 0;
    int cpuUsada = 0;
    int contador = 0;
    cout << "Modulos seleccionados: ";
    for(int i=0;i<poblacion[mejor].size();i++) {
        if (poblacion[mejor][i] == 1) {
            cout << i + 1 << " ";
            ramUsada += RAM[i];
            cpuUsada += CPU[i];
        }
        if (poblacion[mejor][i] == 1 and criticos[i] == 1) {
            contador++;
        }
    }


    cout << "(RAM:" << ramUsada << "/"<<RAM_MAX<<"GB, CPU:"<< cpuUsada << "/"<<CPU_MAX<<"vCPUs, Criticos:"<<contador<<")"<<endl;

    cout<<"Valor operativo total: " << calculafitness(poblacion[mejor],paq)<<" puntos"<< endl;


    cout << endl;
    // return peso-calculafitness(poblacion[mejor],paq);
}

void solve(int *RAM,int *CPU,int *valor,int *criticos,int n,int m,int c,int incompatibles[N][M]) {
    vector<vector<int> > poblacion;
    generapoblacion(poblacion,RAM,n,m,CPU, c,criticos,incompatibles);
    for (int i = 0; i < ITERACIONES; i++) {
        vector<vector<int> > selec;
        seleccion(poblacion,selec,RAM,n,m,CPU,c,valor);
        casamiento(poblacion,selec,RAM,n,m,CPU,c,criticos,incompatibles);
        mataclon(poblacion);
        mutacion((poblacion),selec,RAM,n,m,CPU,c,criticos,incompatibles);
        inversion(poblacion,selec,RAM,n,m,CPU,c,criticos,incompatibles);
        regenerapoblacion(poblacion,valor);


    }
    muestramejor(poblacion,valor,RAM,CPU,criticos);
}






int main() {
    int RAM[] = {8,14,10,12,18,16,6,14,10,20};
    int CPU[] = {4,8,4,6,10,7,3,8,5,9};
    int valor[] = {180,260,210,250,310,240,150,270,220,340};
    int criticos[] ={1,0,0,1,0,0,1,0,1,0};
    int incompatibles[N][M] = {
        {2,5},
        {3,8},
        {6,10},
    };
    int n = 10;
    solve(RAM,CPU,valor,criticos,n,RAM_MAX,CPU_MAX,incompatibles);
    return 0;
}