//
// Created by User on 30/11/2026.
//

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <vector>
#include <climits>
#include <ctime>
using namespace std;

struct Pedido {
    char id;
    int peso;
    int zona;
};

struct Camion {
    int id;
    int capacidad;
    int capacidadUsada;
    vector<Pedido> pedidos;
};

// Ordena los pedidos de mayor a menor peso para priorizar los más pesados
bool comparar1(const Pedido &a, const Pedido &b) {
    return a.peso > b.peso;
}

// Verifica si el camión aún tiene capacidad disponible en la solución actual
bool esCamionValido(const vector<vector<int>> &costoEntregaTemp, int i, Pedido pedidoElegido, const vector<Camion> &solucion) {
    int idCamion = costoEntregaTemp[i][0];
    if (solucion[idCamion - 1].capacidad < solucion[idCamion - 1].capacidadUsada + pedidoElegido.peso) {
        return false;
    }
    return true;
}

// Calcula el costo total de la solución sumando el costo fijo por cada zona atendida por camión
int calcularCostoTotal(const vector<Camion> &solucion, const vector<vector<int>> &costo_entrega) {
    int costoTotal = 0;
    for (int i = 0; i < solucion.size(); i++) {
        bool atiendeZona1 = false, atiendeZona2 = false;
        for (int j = 0; j < solucion[i].pedidos.size(); j++) {
            if (solucion[i].pedidos[j].zona == 1) atiendeZona1 = true;
            if (solucion[i].pedidos[j].zona == 2) atiendeZona2 = true;
        }
        if (atiendeZona1) costoTotal += costo_entrega[i][1];
        if (atiendeZona2) costoTotal += costo_entrega[i][2];
    }
    return costoTotal;
}

// Fase de construcción GRASP: selecciona pedidos y camiones mediante listas restringidas de candidatos (RCL) con alpha = 0.20
vector<Camion> faseConstruccion(const vector<Camion> &camiones, vector<Pedido> pedidos, vector<vector<int>> costo_entrega, bool &esFactible) {
    vector<Camion> solucion = camiones;
    for (int i = 0; i < solucion.size(); i++) {
        solucion[i].capacidadUsada = 0;
    }

    vector<vector<int>> costoEntregaTemp = costo_entrega;
    vector<Pedido> pedidosTemp = pedidos;

    while (!pedidosTemp.empty()) {
        // 1. Construcción de RCL1 para seleccionar el pedido (maximizar peso)
        vector<int> RCL1;
        sort(pedidosTemp.begin(), pedidosTemp.end(), comparar1);
        int beta = pedidosTemp[0].peso;
        int tau = pedidosTemp[pedidosTemp.size() - 1].peso;
        double T = beta - 0.20 * (beta - tau);

        for (int i = 0; i < pedidosTemp.size(); ++i) {
            if (pedidosTemp[i].peso >= T) {
                RCL1.push_back(i);
            }
        }

        if (RCL1.empty()) break;

        int indElegido = RCL1[rand() % RCL1.size()];
        Pedido pedidoElegido = pedidosTemp[indElegido];

        // 2. Construcción de RCL2 para seleccionar el camión (minimizar costo de entrega)
        vector<int> RCL2;
        sort(costoEntregaTemp.begin(), costoEntregaTemp.end(), [&](const vector<int> &a, const vector<int> &b) {
            return a[pedidoElegido.zona] < b[pedidoElegido.zona];
        });

        int beta2 = costoEntregaTemp[0][pedidoElegido.zona];
        int tau2 = costoEntregaTemp[costoEntregaTemp.size() - 1][pedidoElegido.zona];
        double T2 = beta2 + 0.20 * (tau2 - beta2);

        // Filtramos solo camiones que cumplen el umbral T2 y tienen capacidad en 'solucion'
        for (int i = 0; i < costoEntregaTemp.size(); ++i) {
            if (costoEntregaTemp[i][pedidoElegido.zona] <= T2 && esCamionValido(costoEntregaTemp, i, pedidoElegido, solucion)) {
                RCL2.push_back(i);
            }
        }

        // Si ningún camión dentro del RCL2 tiene espacio, buscamos entre todos los camiones disponibles
        if (RCL2.empty()) {
            for (int i = 0; i < costoEntregaTemp.size(); ++i) {
                if (esCamionValido(costoEntregaTemp, i, pedidoElegido, solucion)) {
                    RCL2.push_back(i);
                }
            }
        }

        // Si definitivamente no cabe en ningún camión, la solución no es factible
        if (RCL2.empty()) {
            esFactible = false;
            return solucion;
        }

        int indElegido2 = RCL2[rand() % RCL2.size()];
        int idCamionE = costoEntregaTemp[indElegido2][0];

        solucion[idCamionE - 1].capacidadUsada += pedidoElegido.peso;
        solucion[idCamionE - 1].pedidos.push_back(pedidoElegido);

        pedidosTemp.erase(pedidosTemp.begin() + indElegido);
    }

    esFactible = pedidosTemp.empty();
    return solucion;
}

// Ejecuta 1000 iteraciones de construcción GRASP, guarda la mejor solución factible y muestra el resultado
void grasp(const vector<Camion> &camiones, const vector<Pedido> &pedidos, const vector<vector<int>> &costo_entrega) {
    vector<Camion> solucionGlobal;
    int mejorCosto = INT_MAX;
    srand(time(NULL));

    for (int i = 0; i < 1000; i++) {
        bool esFactible = false;
        vector<Camion> solucionLocal = faseConstruccion(camiones, pedidos, costo_entrega, esFactible);

        if (esFactible) {
            int costoLocal = calcularCostoTotal(solucionLocal, costo_entrega);
            if (costoLocal < mejorCosto) {
                mejorCosto = costoLocal;
                solucionGlobal = solucionLocal;
            }
        }
    }

    // Impresión con el formato exacto solicitado en el examen
    for (int i = 0; i < solucionGlobal.size(); ++i) {
        cout << "Camion " << solucionGlobal[i].id << ": ";
        for (int j = 0; j < solucionGlobal[i].pedidos.size(); ++j) {
            cout << solucionGlobal[i].pedidos[j].id;
            if (j < solucionGlobal[i].pedidos.size() - 1) cout << ", ";
        }
        cout << " - " << solucionGlobal[i].capacidadUsada << "/" << solucionGlobal[i].capacidad << " kg" << endl;
    }
    cout << "Costo total: " << mejorCosto << " soles" << endl;
}

int main() {
    vector<Camion> camiones = {
        {1, 40, 0, {}},
        {2, 35, 0, {}},
        {3, 50, 0, {}}
    };

    vector<Pedido> pedidos = {
        {'A', 15, 1},
        {'B', 10, 2},
        {'C', 20, 1},
        {'D', 12, 2},
        {'E', 8, 1},
        {'F', 18, 2}
    };

    vector<vector<int>> costo_entrega = {
        {1, 4, 9},
        {2, 7, 3},
        {3, 5, 6}
    };

    grasp(camiones, pedidos, costo_entrega);
    return 0;
}