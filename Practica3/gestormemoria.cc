#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

const int MEMORIA_TOTAL = 2000;
const int UNIDAD_MINIMA = 100;

struct Proceso {
    string nombre;
    int llegada;
    int memoria;
    int duracion;
    int fin;
    int estado;
};

struct Particion {
    int inicio;
    int tam;
    int proceso;
};

vector<Proceso> procesos;
vector<Particion> particiones;

ofstream salida;
ofstream grafica;


bool leer_fichero() {
    ifstream fichero("SO.txt");
    Proceso p;
    bool correcto = true;

    if (!fichero.is_open()) {
        cout << "Error al abrir SO.txt" << endl;
        correcto = false;
    } 
    else {
        while (correcto && fichero >> p.nombre) {
            if (!(fichero >> p.llegada >> p.memoria >> p.duracion)) {
                correcto = false;
            } 
            else if (p.memoria <= 0 || p.memoria > MEMORIA_TOTAL || p.llegada < 0 || p.duracion <= 0) {
                correcto = false;
            } 
            else {
                p.memoria = ((p.memoria + UNIDAD_MINIMA - 1)/ UNIDAD_MINIMA) * UNIDAD_MINIMA;

                p.estado = 0;
                p.fin = 0;

                procesos.push_back(p);
            }
        }

        if (fichero.bad() || procesos.empty()) {
            correcto = false;
        }

        fichero.close();
    }

    return correcto;
}


void inicializar_memoria() {
    Particion hueco;

    hueco.inicio = 0;
    hueco.tam = MEMORIA_TOTAL;
    hueco.proceso = -1;

    particiones.push_back(hueco);
}


int menu() {
    int opcion = 0;

    cout << "GESTION DE MEMORIA" << endl;
    cout << "1. Mejor hueco" << endl;
    cout << "2. Peor hueco" << endl;

    do {
        cout << "Selecciona una opcion: ";

        if (!(cin >> opcion)) {
            opcion = -1;
        } 
        else if (opcion != 1 && opcion != 2) {
            cout << "Opcion incorrecta" << endl;
        }
    } while (opcion != 1 && opcion != 2 && opcion != -1);

    return opcion;
}


int mejor_hueco(int tam) {
    int mejor = -1;

    for (int i = 0; i < (int)particiones.size(); i++) {
        if (particiones[i].proceso == -1 && particiones[i].tam >= tam) {

            if (mejor == -1 ||particiones[i].tam < particiones[mejor].tam) {
                mejor = i;
            }
        }
    }

    return mejor;
}


int peor_hueco(int tam) {
    int peor = -1;

    for (int i = 0; i < (int)particiones.size(); i++) {
        if (particiones[i].proceso == -1 && particiones[i].tam >= tam) {

            if (peor == -1 || particiones[i].tam > particiones[peor].tam) {
                peor = i;
            }
        }
    }

    return peor;
}


void asignar_memoria(int p, int hueco, int tiempo) {
    int tam = procesos[p].memoria;
    int sobrante = particiones[hueco].tam - tam;
    Particion nueva;

    if (sobrante > 0) {
        nueva.inicio = particiones[hueco].inicio + tam;
        nueva.tam = sobrante;
        nueva.proceso = -1;

        particiones.insert(particiones.begin() + hueco + 1, nueva);
    }

    particiones[hueco].tam = tam;
    particiones[hueco].proceso = p;

    procesos[p].estado = 1;
    procesos[p].fin = tiempo + procesos[p].duracion;
}


void unir_huecos() {
    int i = 0;

    while (i < (int)particiones.size() - 1) {
        if (particiones[i].proceso == -1 && particiones[i + 1].proceso == -1) {

            particiones[i].tam += particiones[i + 1].tam;

            particiones.erase(particiones.begin() + i + 1);
        } 
        else {
            i++;
        }
    }
}


void liberar_memoria(int p) {
    for (int i = 0; i < (int)particiones.size(); i++) {
        if (particiones[i].proceso == p) {
            particiones[i].proceso = -1;
        }
    }

    procesos[p].estado = 2;

    unir_huecos();
}


void guardar_estado(int tiempo) {
    int p;

    salida << tiempo;

    for (int i = 0; i < (int)particiones.size(); i++) {
        p = particiones[i].proceso;

        salida << " [" << particiones[i].inicio << " ";

        if (p == -1) {
            salida << "hueco";
        }
        else {
            salida << procesos[p].nombre;
        }

        salida << " " << particiones[i].tam << "]";
    }

    salida << endl;
}


void iniciar_grafica(int opcion) {
    grafica << "<html><head><meta charset='UTF-8'>";
    grafica << "<style>";
    grafica << "body{font-family:Arial;}";
    grafica << ".memoria{display:flex;width:100%;}";
    grafica << ".memoria div{border:1px solid black;"<< "box-sizing:border-box;text-align:center;"
    << "font-size:12px;padding:8px 0;" << "min-width:0;overflow:hidden;}";
    grafica << ".hueco{background-color:lightgray;}";
    grafica << ".ocupado{background-color:lightblue;}";
    grafica << "</style></head><body>";

    if (opcion == 1) {
        grafica << "<h1>Algoritmo de mejor hueco</h1>";
    } 
    else {
        grafica << "<h1>Algoritmo de peor hueco</h1>";
    }

    grafica << "<p>Azul: memoria ocupada</p>";
    grafica << "<p>Gris: memoria libre</p>";
}

// Representacion grafica de la memoria
void representar_memoria(int tiempo) {
    int p;
    double ancho;

    grafica << "<p>Instante: " << tiempo << "</p>";
    grafica << "<div class='memoria'>";

    for (int i = 0; i < (int)particiones.size(); i++) {
        p = particiones[i].proceso;

        ancho = particiones[i].tam * 100.0 / MEMORIA_TOTAL;

        if (p == -1) {
            grafica << "<div class='hueco' style='width:" << ancho << "%'>Hueco<br>";
        } 
        else {
            grafica << "<div class='ocupado' style='width:" << ancho << "%'>"
             << procesos[p].nombre << "<br>";
        }

        grafica << particiones[i].tam << "</div>";
    }

    grafica << "</div>" << endl;
}


void simular(int opcion) {
    int tiempo = 0;
    int finalizados = 0;
    int hueco;

    while (finalizados < (int)procesos.size()) {

        for (int i = 0; i < (int)procesos.size(); i++) {
            if (procesos[i].estado == 1 && procesos[i].fin == tiempo) {

                liberar_memoria(i);
                finalizados++;

                guardar_estado(tiempo);
                representar_memoria(tiempo);
            }
        }

        
        for (int i = 0; i < (int)procesos.size(); i++) {
            if (procesos[i].estado == 0 && procesos[i].llegada <= tiempo) {

                if (opcion == 1) {
                    hueco = mejor_hueco(procesos[i].memoria);
                } 
                else {
                    hueco = peor_hueco(procesos[i].memoria);
                }

                if (hueco != -1) {
                    asignar_memoria(i, hueco, tiempo);

                    guardar_estado(tiempo);
                    representar_memoria(tiempo);
                }
            }
        }

        tiempo++;
    }
}


int main() {
    int opcion;
    int resultado = 0;

    if (!leer_fichero()) {
        cout << "Error en el fichero de entrada" << endl;
        resultado = 1;
    } 
    else {
        inicializar_memoria();

        opcion = menu();

        if (opcion == -1) {
            cout << "Opcion incorrecta" << endl;
            resultado = 1;
        } 
        else {
            salida.open("particiones.txt");
            grafica.open("memoria.html");

            if (!salida.is_open() || !grafica.is_open()) {
                cout << "Error al crear los ficheros de salida" << endl;
                resultado = 1;
            } 
            else {
                iniciar_grafica(opcion);

                simular(opcion);

                grafica << "</body></html>";

                cout << endl;
                cout << "Simulacion finalizada correctamente" << endl;
                cout << "Resultados guardados en particiones.txt" << endl;
                cout << "Representacion grafica en memoria.html" << endl;
            }

            salida.close();
            grafica.close();
        }
    }

    return resultado;
}
