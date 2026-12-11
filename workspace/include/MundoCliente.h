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
#include "Socket.h"

class MundoCliente
{
private:
    Socket servidor;         // Socket de comunicación con el servidor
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
