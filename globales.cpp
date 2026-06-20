#include "globales.h"
using namespace std;

queue<Paquete> colaEspera;
queue<Paquete> colaProcesamiento;

mutex mtxColaEspera;
mutex mtxColaProcesamiento;
mutex mtxId;
mutex mtxConsola;
mutex mtxMetricas;
mutex mtxLiberacion;
mutex mtxAsignacion;
mutex mtxRand;

Semaforo espaciosDisponibles;
Semaforo paquetesDisponibles;

int idGlobal = 1;
bool finProduccion = false;
int paquetes = 20;
int CANT_PRODUCTORES = 2;
int CANT_CONSUMIDORES = 2;
int cantidadBase = paquetes / CANT_PRODUCTORES;
int resto = paquetes % CANT_PRODUCTORES;

int totalAlta = 0;
int totalBaja = 0;
double esperaAlta = 0;
double esperaBaja = 0;

int N = 3;

bool ventanaActiva = false;

int contadorVentana = 0;

int vecesVentanaActivada = 0;
int paquetesCubiertosVentana = 0;
