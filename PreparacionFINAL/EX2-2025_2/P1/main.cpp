//
// Created by User on 30/11/2026.
//

#include <iostream>
#include <iomanip>
#include <algorithm>
#include <vector>
using namespace std;

struct Pedido {
    char id;
    int peso;
    int zona;
};

struct Camion{
    int id;
    int capacidad;
    int capacidadUsada;
    vector<Pedido> pedidos;
};

bool comparar1(Pedido &a, Pedido &b) {
    return a.peso > b.peso;
}

bool esCamionValido(vector<vector<int>> costoEntregaTemp,int i,Pedido pedidoElegido,vector<Camion> camiones) {
    int idCamion=costoEntregaTemp[i][0];
    if (camiones[idCamion-1].capacidad<camiones[idCamion-1].capacidadUsada+pedidoElegido.peso) {
        return false;
    }
    return true;
}

vector<Camion> faseConstruccion(vector<Camion>&camiones, vector<Pedido> pedidos, vector<vector<int>> costo_entrega) {
    vector<Camion> solucion;
    solucion.resize(camiones.size());
    for(int i = 0; i < camiones.size(); i++) {
        solucion[i].id = camiones[i].id;
        solucion[i].capacidad = camiones[i].capacidad;
        solucion[i].capacidadUsada = 0;
    }
    vector<vector<int>> costoEntregaTemp=costo_entrega;
    vector<Pedido> pedidosTemp=pedidos;
    while (!pedidosTemp.empty()) {
        //primero vemos pedidos y despues camiones
        vector<int> RCL1;
        sort(pedidosTemp.begin(), pedidosTemp.end(), comparar1);
        int beta=pedidosTemp[0].peso;
        int tau=pedidosTemp[pedidosTemp.size()-1].peso;

        int T = beta+0.20*(tau-beta);

        for (int i = 0; i < pedidosTemp.size(); ++i) {
            if (pedidosTemp[i].peso >= T) {
                RCL1.push_back(i);
            }
        }

        if (RCL1.empty()) break;

        int indrand=rand()%RCL1.size();
        int indElegido=RCL1[indrand];

        Pedido pedidoElegido = pedidosTemp[indElegido];

        //segundo, vemos el camion a elegir, debe ser menor costo posible

        vector<int> RCL2;

        sort(costoEntregaTemp.begin(), costoEntregaTemp.end(), [&](vector<int>& a, vector<int>& b) {
            return a[pedidoElegido.zona]<b[pedidoElegido.zona];
        });

        int beta2=costoEntregaTemp[0][pedidoElegido.zona];
        int tau2=costoEntregaTemp[costoEntregaTemp.size()-1][pedidoElegido.zona];

        int T2=beta2+0.20*(tau2-beta2);
        //cambiariamos la seleccion del RCL a solo los que no tienen el carro lleno
        for (int i = 0; i < costoEntregaTemp.size(); ++i) {
            if (costoEntregaTemp[i][pedidoElegido.zona]<=T2 and esCamionValido(costoEntregaTemp, i, pedidoElegido, camiones)) {
                RCL2.push_back(i);
            }
        }

        if (RCL2.empty()) break;

        int idrand2=rand()%RCL2.size();
        int indElegido2=RCL2[idrand2];

        vector<int> costoDeCamionElegido=costoEntregaTemp[indElegido2];

        int idCamionE=costoDeCamionElegido[0];
        solucion[idCamionE-1].capacidadUsada+=pedidoElegido.peso;
        solucion[idCamionE-1].pedidos.push_back(pedidoElegido);

        pedidosTemp.erase(pedidosTemp.begin()+indElegido);
    }

    return solucion;
}

void grasp(vector<Camion>& camiones, const vector<Pedido> pedidos,const vector<vector<int>>costo_entrega) {
    vector<Camion> solucionGlobal;
    srand(time(NULL));
    for (int i = 0; i < 1000; i++) {
        vector<Camion> solucionLocal = faseConstruccion(camiones, pedidos, costo_entrega);

        solucionGlobal=solucionLocal;
    }

    cout<<"Mostrar"<<endl;
    for (int i = 0; i < solucionGlobal.size(); ++i) {
        cout<<" Camion "<<i<<" -> Pedidos: ";
        for (int j = 0; j < solucionGlobal[i].pedidos.size(); ++j) {
            cout<<solucionGlobal[i].pedidos[j].id<<" ";
        }
        cout<<" Uso total: "<<solucionGlobal[i].capacidadUsada<<"/"<<solucionGlobal[i].capacidad;
        cout<<endl;
    }


}

int main(){
    int N=3;
    vector<Camion> camiones={
        {1,40},
        {2,35},
        {3,50}
    };

    vector<Pedido> pedidos={
        {'A',15,1},
        {'B',10,2},
        {'C',20,1},
        {'D',12,2},
        {'E',8,1},
        {'F',18,2},
    };

    vector<vector<int>>costo_entrega={
        {1,4,9},
        {2,7,3},
        {3,5,6}
    };

    grasp(camiones, pedidos, costo_entrega);


}
