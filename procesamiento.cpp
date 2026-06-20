#include "procesamiento.h"
#include "globales.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <ctime>
using namespace std;

void productor(int idProductor, int cantidadPaquetes)
{
    srand(time(0));
    for(int i=0; i<cantidadPaquetes; i++)
    {
        Paquete p;
        {
            lock_guard<mutex> lockId(mtxId);
            p.id = idGlobal++;
        }

        {
            lock_guard<mutex> lockRand(mtxRand);
            p.prioridad = rand() % 2;
        }

        p.prioridadOriginal = p.prioridad;
        p.tiempoIngreso = time(0);

        this_thread::sleep_for(chrono::milliseconds(90));
        {
            lock_guard<mutex> lock(mtxColaEspera);
            colaEspera.push(p);
            lock_guard<mutex> lockC(mtxConsola);
            cout << "[PRODUCTOR "<< idProductor<< "] produjo paquete "<< p.id<< " | prioridad: "<< p.prioridad<< endl;
        }
        signal(paquetesDisponibles);
    }
}

void consumidor(int idConsumidor)
{
    while(true)
    {
        wait(paquetesDisponibles);
        Paquete p;
        {
            lock_guard<mutex> lock(mtxColaEspera);
            if(colaEspera.empty())
            {
                if(finProduccion)
                {
                    break;
                }
                continue;
            }

            queue<Paquete> aux;
            long tiempoActual = time(0);

            bool agingAplicado = false;
            bool altaEncontrada = false;
            bool bajaEncontrada = false;

            if(ventanaActiva)
            {
                queue<Paquete> temp;
                while(!colaEspera.empty())
                {
                    Paquete actual = colaEspera.front();
                    colaEspera.pop();

                    if(!bajaEncontrada && actual.prioridad == 0)
                    {
                        p = actual;
                        bajaEncontrada = true;
                        continue;
                    }
                    temp.push(actual);
                }

                if(bajaEncontrada)
                {
                    contadorVentana--;

                    {
                        lock_guard<mutex> lockC(mtxConsola);
                        cout << "[VENTANA] paquete "<< p.id
                             << " atendido por equidad | quedan "<< contadorVentana
                             << " en ventana"<< endl;
                    }

                    {
                        lock_guard<mutex> lockM(mtxMetricas);
                        paquetesCubiertosVentana++;
                    }

                    if(contadorVentana <= 0)
                    {
                        ventanaActiva = false;
                        lock_guard<mutex> lockC(mtxConsola);
                        cout << "[VENTANA] ventana finalizada, vuelve politica normal"<< endl;
                    }

                    while(!temp.empty())
                    {
                        colaEspera.push(temp.front());
                        temp.pop();
                    }
                }
                else
                {

                    while(!temp.empty())
                    {
                        colaEspera.push(temp.front());
                        temp.pop();
                    }

                    {
                        lock_guard<mutex> lockC(mtxConsola);
                        cout << "[VENTANA] no hay baja disponible, procesando alta por disponibilidad"<< endl;
                    }

                    goto politica_normal;
                }
            }
            else
            {
                politica_normal:

                while(!colaEspera.empty())
                {
                    Paquete actual = colaEspera.front();
                    colaEspera.pop();

                    if(!agingAplicado && actual.prioridad == 0 && (tiempoActual - actual.tiempoIngreso) >= 6)
                    {
                        actual.prioridad = 1;
                        p = actual;
                        agingAplicado = true;

                        {
                            lock_guard<mutex> lockC(mtxConsola);
                            cout << "[AGING] paquete "<< actual.id<< " subio a prioridad ALTA"<< endl;
                        }

                        if(!ventanaActiva)
                        {
                            ventanaActiva = true;
                            contadorVentana = N;

                            lock_guard<mutex> lockM(mtxMetricas);
                            vecesVentanaActivada++;

                            lock_guard<mutex> lockC(mtxConsola);
                            cout << "[VENTANA] activada por aging | durara "<< N<< " paquetes"<< endl;
                        }

                        continue;
                    }

                    aux.push(actual);
                }

                if(!agingAplicado)
                {
                    queue<Paquete> temp;
                    while(!aux.empty())
                    {
                        Paquete actual = aux.front();
                        aux.pop();

                        if(!altaEncontrada && actual.prioridad == 1)
                        {
                            p = actual;
                            altaEncontrada = true;
                            continue;
                        }

                        temp.push(actual);
                    }
                    aux = temp;
                }

                if(!agingAplicado && !altaEncontrada)
                {
                    p = aux.front();
                    aux.pop();

                    if(!ventanaActiva)
                    {
                        ventanaActiva = true;
                        contadorVentana = N;

                        lock_guard<mutex> lockM(mtxMetricas);
                        vecesVentanaActivada++;

                        lock_guard<mutex> lockC(mtxConsola);
                        cout << "[VENTANA] activada por equidad FIFO | durara "<< N<< " paquetes"<< endl;
                    }
                }

                while(!aux.empty())
                {
                    colaEspera.push(aux.front());
                    aux.pop();
                }
            }
        }

        wait(espaciosDisponibles);
        {
            lock_guard<mutex> lock(mtxAsignacion);
            this_thread::sleep_for(chrono::milliseconds(420));
            {
                lock_guard<mutex> lockCola(mtxColaProcesamiento);
                colaProcesamiento.push(p);
            }
        }

        {
            lock_guard<mutex> lockConsola(mtxConsola);
            cout << "--- [CONSUMIDOR "<< idConsumidor<< "] procesa paquete "<< p.id<< " | prioridad: "<< p.prioridad<< endl;
        }

        this_thread::sleep_for(chrono::milliseconds(550));

        {
            lock_guard<mutex> lockL(mtxLiberacion);
            this_thread::sleep_for(chrono::milliseconds(270));
            {
                lock_guard<mutex> lockPros(mtxColaProcesamiento);
                if(!colaProcesamiento.empty())
                {
                    long tiempoFinal = time(0);
                    double tiempoEspera = tiempoFinal - p.tiempoIngreso;

                    lock_guard<mutex> lockMet(mtxMetricas);

                    if(p.prioridadOriginal == 1)
                    {
                        totalAlta++;
                        esperaAlta += tiempoEspera;
                    }
                    else
                    {
                        totalBaja++;
                        esperaBaja += tiempoEspera;
                    }

                    colaProcesamiento.pop();
                    lock_guard<mutex> lock2(mtxConsola);
                    cout<< "[CONSUMIDOR "<< idConsumidor<< "] finalizo paquete "<< p.id<< endl;
                }
            }
        }

        signal(espaciosDisponibles);
    }

    lock_guard<mutex> lockC(mtxConsola);
    cout <<"[CONSUMIDOR "<< idConsumidor<< "] termino ejecucion."<< endl;
}
