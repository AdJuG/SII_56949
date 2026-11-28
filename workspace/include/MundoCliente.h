#pragma once

#include <vector>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemsCompartida.h"

class MundoCliente  
{
private:
    int fd_fifo_estado;      // FIFO servidor -> cliente (lectura de coordenadas)
    int fd_fifo_comandos;    // FIFO cliente -> servidor (escritura de teclas)
    int puntos1;
    int puntos2;
    DatosMemCompartida* pMemCompartida = nullptr;

public:
    void Init();
    MundoCliente();
    virtual ~MundoCliente();	
	
    void InitGL();	
    void OnKeyboardDown(unsigned char key, int x, int y);
    void OnTimer(int value);
    void OnDraw();	

    Esfera esfera;
    std::vector<Plano> paredes;
    Plano fondo_izq;
    Plano fondo_dcho;
    Raqueta jugador1;
    Raqueta jugador2;
};