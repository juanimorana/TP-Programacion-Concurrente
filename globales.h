#ifndef GLOBALES_H_INCLUDED
#define GLOBALES_H_INCLUDED
#include <queue>
#include <vector>
#include <mutex>
#include "paquete.h"
#include "semaforos.h"
#include "prioridades.h"

using namespace std;

extern queue<Paquete> colaEspera;
extern queue<Paquete> colaProcesamiento;

extern mutex mtxColaEspera;
extern mutex mtxColaProcesamiento;
extern mutex mtxId;
extern mutex mtxConsola;
extern mutex mtxMetricas;
extern mutex mtxLiberacion;
extern mutex mtxAsignacion;
extern mutex mtxRand;

extern Semaforo espaciosDisponibles;
extern Semaforo paquetesDisponibles;

extern int idGlobal;
extern bool finProduccion;
extern int paquetes;
extern int CANT_PRODUCTORES;
extern int CANT_CONSUMIDORES;
extern int cantidadBase;
extern int resto;

extern int totalAlta;
extern int totalBaja;
extern double esperaAlta;
extern double esperaBaja;

extern int N;
extern bool ventanaActiva;
extern int contadorVentana;

extern int vecesVentanaActivada;
extern int paquetesCubiertosVentana;

#endif
