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

struct MensajePunto {
    int idJugador;
    int puntos;
    bool finJuego;
};

void* hilo_comandos(void* d);

class MundoServidor  
{
private:
    int fd_fifo_logger;      // FIFO hacia el logger (/tmp/fifo_tenis)
    int fd_fifo_estado;      // FIFO servidor -> cliente (coordenadas)
    int fd_fifo_comandos;    // FIFO cliente -> servidor (teclas)
    pthread_t thid1;         // Identificador del hilo de lectura de comandos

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
    void RecibeComandosJugador();

    Esfera esfera;
    std::vector<Plano> paredes;
    Plano fondo_izq;
    Plano fondo_dcho;
    Raqueta jugador1;
    Raqueta jugador2;
};