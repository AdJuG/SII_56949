#pragma once

#include <vector>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "Socket.h"

struct MensajePunto {
    int idJugador;
    int puntos;
    bool finJuego;
};

void* hilo_conexiones(void* d);
void* hilo_comandos(void* d);

class MundoServidor  
{
private:
    int fd_fifo_logger;      // FIFO hacia el logger (/tmp/fifo_tenis)
    pthread_t thid_conexiones;
    pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER; // Protege conexiones

    
    int puntos1;
    int puntos2;

public:
    void Init();
    MundoServidor();
    virtual ~MundoServidor();	
	
    void InitGL();	
    void OnKeyboardDown(unsigned char key, int x, int y);
    void OnTimer(int value);
    void OnDraw();	
    
    void GestionaConexiones();
    void RecibeComandosJugador(int indice);
    void EnviaEstado();

    Socket servidor;                    // Socket de conexión (el que escucha)
    std::vector<Socket> conexiones;     // Un socket de comunicación por cliente
    std::vector<std::string> nombres;

    Esfera esfera;
    std::vector<Plano> paredes;
    Plano fondo_izq;
    Plano fondo_dcho;
    Raqueta jugador1;
    Raqueta jugador2;
};
