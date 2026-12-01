#include <iostream>
#include <vector>
#include <map>
#include <ctime>
#include <cmath>
#include <algorithm>

#define ITERACIONES 500
#define NUMIND 20
#define TSELECCION 0.3
#define PCASAMIENTO 0.5
#define TMUTACION 0.1
#define RAM_MAX 64
#define CPU_MAX 32
#define NMOD 10        // N: cantidad de modulos candidatos
#define NINCOMP 3      // cantidad de parejas incompatibles

using namespace std;

/*
 * REPRESENTACION ENTERA DEL CROMOSOMA
 * -----------------------------------
 * Cada individuo es un vector de NMOD genes (huecos). Cada gen es un ENTERO:
 *    0      -> hueco vacio (no se activa ningun modulo)
 *    1..NMOD -> numero del modulo que se activa en ese hueco
 * Ejemplo: {1,3,4,5,7,9,0,0,0,0} = modulos 1 3 4 5 7 9 activos.
 * Un modulo repetido en dos huecos es una ABERRACION (no se puede activar 2 veces).
 */

// ---------------------------------------------------------------
// Suma un atributo (RAM, CPU o valor) de los modulos activos.
// Solucion: recorre los genes; si el gen es != 0, suma atrib[gen-1].
// ---------------------------------------------------------------
int sumar(const vector<int> &ind, int *atrib) {
    int suma = 0;
    for (int i = 0; i < (int)ind.size(); i++)
        if (ind[i] != 0)
            suma += atrib[ind[i] - 1];
    return suma;
}

// ---------------------------------------------------------------
// Verifica si el modulo mod (1..NMOD) esta activo en el cromosoma.
// Solucion: busqueda lineal del valor entero dentro del cromosoma.
// ---------------------------------------------------------------
bool estaActivo(const vector<int> &ind, int mod) {
    for (int i = 0; i < (int)ind.size(); i++)
        if (ind[i] == mod) return true;
    return false;
}

// ---------------------------------------------------------------
// FUNCION ABERRACION: retorna true si el individuo es invalido.
// Solucion: descarta si hay modulos repetidos, si excede RAM (M),
// si excede CPU (C), si tiene menos de 2 criticos o si activa una
// pareja incompatible (usando la matriz de incompatibles).
// ---------------------------------------------------------------
bool aberracion(const vector<int> &ind, int m, int *RAM, int c, int *CPU,
                int *criticos, int incompatibles[NINCOMP][2]) {
    // 1) genes en rango y sin modulos repetidos
    int veces[NMOD + 1] = {0};
    for (int i = 0; i < (int)ind.size(); i++) {
        if (ind[i] < 0 or ind[i] > NMOD) return true;
        if (ind[i] != 0) {
            veces[ind[i]]++;
            if (veces[ind[i]] > 1) return true;
        }
    }
    // 2) capacidad de RAM y CPU
    if (sumar(ind, RAM) > m) return true;
    if (sumar(ind, CPU) > c) return true;
    // 3) al menos 2 modulos criticos activos
    int contador = 0;
    for (int i = 0; i < NMOD; i++)
        if (criticos[i] == 1 and estaActivo(ind, i + 1)) contador++;
    if (contador < 2) return true;
    // 4) parejas incompatibles
    for (int i = 0; i < NINCOMP; i++)
        if (estaActivo(ind, incompatibles[i][0]) and
            estaActivo(ind, incompatibles[i][1])) return true;
    return false;
}

// ---------------------------------------------------------------
// FUNCION FITNESS: valor operativo total de los modulos activos.
// Solucion: suma el valor de cada modulo representado por los genes.
// ---------------------------------------------------------------
int calculafitness(const vector<int> &cromo, int *valor) {
    return sumar(cromo, valor);
}

// ---------------------------------------------------------------
// POBLACION INICIAL: NUMIND individuos validos.
// Solucion: genera genes enteros aleatorios en [0, NMOD] y solo
// acepta el individuo si no es aberracion.
// ---------------------------------------------------------------
void generapoblacion(vector<vector<int>> &poblacion, int m, int *RAM, int c,
                     int *CPU, int *criticos, int incompatibles[NINCOMP][2]) {
    int cont = 0;
    srand(time(NULL));
    while (cont < NUMIND) {
        vector<int> individuo(NMOD);
        for (int i = 0; i < NMOD; i++)
            individuo[i] = rand() % (NMOD + 1);   // entero 0..NMOD
        if (!aberracion(individuo, m, RAM, c, CPU, criticos, incompatibles)) {
            poblacion.push_back(individuo);
            cont++;
        }
    }
}

// ---------------------------------------------------------------
// SUPERVIVENCIA: porcentaje (0-100) de cada individuo segun su fitness.
// Solucion: fitness del individuo / suma de fitness de la poblacion.
// ---------------------------------------------------------------
void calculasupervivencia(const vector<vector<int>> &poblacion,
                          vector<int> &supervivencia, int *valor) {
    int sumafitness = 0;
    for (int i = 0; i < (int)poblacion.size(); i++)
        sumafitness += calculafitness(poblacion[i], valor);
    for (int i = 0; i < (int)poblacion.size(); i++) {
        int superfit = (int)round(100.0 * calculafitness(poblacion[i], valor) / sumafitness);
        supervivencia.push_back(superfit);
    }
}

// ---------------------------------------------------------------
// CARGA DE RULETA: 100 casillas, cada individuo ocupa tantas como
// su % de supervivencia. Se controla cont<100 por el redondeo y las
// casillas sobrantes quedan en -1.
// ---------------------------------------------------------------
void cargaruleta(const vector<int> &supervivencia, int *ruleta) {
    for (int i = 0; i < 100; i++) ruleta[i] = -1;
    int cont = 0;
    for (int i = 0; i < (int)supervivencia.size(); i++)
        for (int j = 0; j < supervivencia[i] and cont < 100; j++)
            ruleta[cont++] = i;
}

// ---------------------------------------------------------------
// SELECCION DE PADRES por ruleta: elige TSELECCION*poblacion padres.
// Solucion: se sortea un ticket 0..99; si cae en -1 se vuelve a sortear.
// ---------------------------------------------------------------
void seleccion(const vector<vector<int>> &poblacion, vector<vector<int>> &padres,
               int *valor) {
    int ruleta[100];
    vector<int> supervivencia;
    calculasupervivencia(poblacion, supervivencia, valor);
    cargaruleta(supervivencia, ruleta);
    int npadres = (int)round(poblacion.size() * TSELECCION);
    while ((int)padres.size() < npadres) {
        int ticket = rand() % 100;
        if (ruleta[ticket] != -1)
            padres.push_back(poblacion[ruleta[ticket]]);
    }
}

// ---------------------------------------------------------------
// CREA HIJO: cruce de un punto al PCASAMIENTO (50%).
// Solucion: primera parte de los genes del padre y el resto de la madre.
// ---------------------------------------------------------------
void creahijo(const vector<int> &padre, const vector<int> &madre,
              vector<int> &hijo) {
    int posi = (int)round(padre.size() * PCASAMIENTO);
    for (int i = 0; i < posi; i++)
        hijo.push_back(padre[i]);
    for (int i = posi; i < (int)madre.size(); i++)
        hijo.push_back(madre[i]);
}

// ---------------------------------------------------------------
// CASAMIENTO: todos los padres contra todos (i != j).
// Solucion: la poblacion se recibe POR REFERENCIA para conservar los
// hijos; se descarta cada hijo que sea aberracion.
// ---------------------------------------------------------------
void casamiento(vector<vector<int>> &poblacion, const vector<vector<int>> &padres,
                int m, int *RAM, int c, int *CPU, int *criticos,
                int incompatibles[NINCOMP][2]) {
    for (int i = 0; i < (int)padres.size(); i++)
        for (int j = 0; j < (int)padres.size(); j++)
            if (i != j) {
                vector<int> hijo;
                creahijo(padres[i], padres[j], hijo);
                if (!aberracion(hijo, m, RAM, c, CPU, criticos, incompatibles))
                    poblacion.push_back(hijo);
            }
}

// ---------------------------------------------------------------
// MUTACION (entera): a una copia de cada padre se le reemplazan
// nmut genes por un entero aleatorio en [0, NMOD]; se agrega a la
// poblacion solo si no es aberracion.
// ---------------------------------------------------------------
void mutacion(vector<vector<int>> &poblacion, const vector<vector<int>> &padres,
              int m, int *RAM, int c, int *CPU, int *criticos,
              int incompatibles[NINCOMP][2]) {
    int nmut = (int)round(NMOD * TMUTACION);
    for (int i = 0; i < (int)padres.size(); i++) {
        vector<int> mutante = padres[i];
        for (int k = 0; k < nmut; k++)
            mutante[rand() % NMOD] = rand() % (NMOD + 1);
        if (!aberracion(mutante, m, RAM, c, CPU, criticos, incompatibles))
            poblacion.push_back(mutante);
    }
}

// ---------------------------------------------------------------
// MATACLON: elimina individuos repetidos.
// Solucion: el orden de los genes no cambia el conjunto de modulos,
// por eso se usa como llave el cromosoma ORDENADO en un map.
// ---------------------------------------------------------------
void mataclon(vector<vector<int>> &poblacion) {
    map<vector<int>, vector<int>> indunicos;
    for (int i = 0; i < (int)poblacion.size(); i++) {
        vector<int> llave = poblacion[i];
        sort(llave.begin(), llave.end());
        indunicos[llave] = poblacion[i];
    }
    poblacion.clear();
    for (map<vector<int>, vector<int>>::iterator it = indunicos.begin();
         it != indunicos.end(); it++)
        poblacion.push_back(it->second);
}

// ---------------------------------------------------------------
// REGENERACION: quita clones, ordena por fitness (mayor primero) y
// conserva solo los NUMIND mejores individuos.
// ---------------------------------------------------------------
void regenerapoblacion(vector<vector<int>> &poblacion, int *valor) {
    mataclon(poblacion);
    sort(poblacion.begin(), poblacion.end(),
         [valor](const vector<int> &a, const vector<int> &b) {
             return calculafitness(a, valor) > calculafitness(b, valor);
         });
    if ((int)poblacion.size() > NUMIND)
        poblacion.erase(poblacion.begin() + NUMIND, poblacion.end());
}

// ---------------------------------------------------------------
// IMPRESION DEL MEJOR: primero busca el de mayor fitness y luego
// imprime sus modulos (en orden), RAM, CPU y cantidad de criticos.
// ---------------------------------------------------------------
void muestramejor(const vector<vector<int>> &poblacion, int *valor, int *RAM,
                  int *CPU, int *criticos) {
    int mejor = 0;
    for (int i = 1; i < (int)poblacion.size(); i++)
        if (calculafitness(poblacion[i], valor) > calculafitness(poblacion[mejor], valor))
            mejor = i;

    cout << "Modulos seleccionados: ";
    int ramUsada = 0, cpuUsada = 0, ncrit = 0;
    for (int mod = 1; mod <= NMOD; mod++)
        if (estaActivo(poblacion[mejor], mod)) {
            cout << mod << " ";
            ramUsada += RAM[mod - 1];
            cpuUsada += CPU[mod - 1];
            if (criticos[mod - 1] == 1) ncrit++;
        }
    cout << "(RAM: " << ramUsada << "/" << RAM_MAX << " GB, CPU: " << cpuUsada
         << "/" << CPU_MAX << " vCPUs, Criticos: " << ncrit << ")" << endl;
    cout << "Valor operativo total: " << calculafitness(poblacion[mejor], valor)
         << " puntos" << endl;
}

// ---------------------------------------------------------------
// ALGORITMO GENETICO: poblacion -> (seleccion, casamiento, mutacion,
// regeneracion) x ITERACIONES -> mejor individuo.
// ---------------------------------------------------------------
void solve(int *RAM, int *CPU, int *valor, int *criticos, int m, int c,
           int incompatibles[NINCOMP][2]) {
    vector<vector<int>> poblacion;
    generapoblacion(poblacion, m, RAM, c, CPU, criticos, incompatibles);
    for (int it = 0; it < ITERACIONES; it++) {
        vector<vector<int>> padres;
        seleccion(poblacion, padres, valor);
        casamiento(poblacion, padres, m, RAM, c, CPU, criticos, incompatibles);
        mutacion(poblacion, padres, m, RAM, c, CPU, criticos, incompatibles);
        regenerapoblacion(poblacion, valor);
    }
    muestramejor(poblacion, valor, RAM, CPU, criticos);
}

int main() {
    int RAM[]      = {8, 14, 10, 12, 18, 16, 6, 14, 10, 20};
    int CPU[]      = {4, 8, 4, 6, 10, 7, 3, 8, 5, 9};
    int valor[]    = {180, 260, 210, 250, 310, 240, 150, 270, 220, 340};
    int criticos[] = {1, 0, 0, 1, 0, 0, 1, 0, 1, 0};
    int incompatibles[NINCOMP][2] = {{2, 5}, {3, 8}, {6, 10}};
    solve(RAM, CPU, valor, criticos, RAM_MAX, CPU_MAX, incompatibles);
    return 0;
}