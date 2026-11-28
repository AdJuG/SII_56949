#include <fstream>
#include "MundoCliente.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define FIFO_ESTADO "/tmp/fifo_estado_tenis"
#define FIFO_COMANDOS "/tmp/fifo_comandos_tenis"

MundoCliente::MundoCliente()
{
    fd_fifo_estado = -1;
    fd_fifo_comandos = -1;
    pMemCompartida = nullptr;
    Init();
}

MundoCliente::~MundoCliente()
{
    if (fd_fifo_estado >= 0) close(fd_fifo_estado);
    if (fd_fifo_comandos >= 0) {
        close(fd_fifo_comandos);
        unlink(FIFO_COMANDOS); // El cliente creó esta FIFO, el cliente la borra
    }
    if (pMemCompartida != nullptr && pMemCompartida != MAP_FAILED) {
        munmap(pMemCompartida, sizeof(DatosMemCompartida));
    }
}

void MundoCliente::InitGL()
{
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
	
    glMatrixMode(GL_PROJECTION);
    gluPerspective(40.0, 800/600.0f, 0.1, 150);
}

static void print(const char *mensaje, int x, int y, float r, float g, float b)
{
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glColor3f(r, g, b);
    glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT) - 18 - y, 0);
    int len = strlen(mensaje);
    for (int i = 0; i < len; i++) 
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, mensaje[i]);
		
    glMatrixMode(GL_TEXTURE);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glEnable(GL_DEPTH_TEST);
}

void MundoCliente::OnDraw()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);	
    glLoadIdentity();
	
    gluLookAt(0.0, 0, 17,
              0.0, 0.0, 0.0,
              0.0, 1.0, 0.0);

    char cad[100];
    sprintf(cad, "Jugador1: %d", puntos1);
    print(cad, 10, 0, 1, 1, 1);
    sprintf(cad, "Jugador2: %d", puntos2);
    print(cad, 650, 0, 1, 1, 1);

    for (size_t i = 0; i < paredes.size(); i++)
        paredes[i].Dibuja();

    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();
    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}

void MundoCliente::OnTimer(int value)
{	
    // 1. Leer todas las coordenadas pendientes de la FIFO sin bloquear GLUT
    if (fd_fifo_estado >= 0) {
        // Activar modo no bloqueante para drenar el búfer hasta el último frame
        int flags = fcntl(fd_fifo_estado, F_GETFL, 0);
        fcntl(fd_fifo_estado, F_SETFL, flags | O_NONBLOCK);

        char cad[200];
        int n;
        while ((n = read(fd_fifo_estado, cad, sizeof(cad))) > 0) {
            sscanf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
                   &esfera.centro.x, &esfera.centro.y,
                   &jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
                   &jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
                   &puntos1, &puntos2);
        }

        if (n == 0) {
            // El servidor cerró la conexión (fin de partida)
            exit(0);
        }
        // Si n == -1 y errno == EAGAIN, simplemente no había datos nuevos aún; GLUT sigue fluido
    }

    // 2. Memoria Compartida para comunicación con el BOT (enviar tecla solo si cambia de estado)
    static int ultima_accion = -2;
    if (pMemCompartida != nullptr && pMemCompartida != MAP_FAILED) {
        pMemCompartida->esfera = esfera;
        pMemCompartida->raqueta1 = jugador1;

        if (pMemCompartida->accion != ultima_accion) {
            ultima_accion = pMemCompartida->accion;
            if (ultima_accion == 1) {
                OnKeyboardDown('w', 0, 0);
            } else if (ultima_accion == -1) {
                OnKeyboardDown('s', 0, 0);
            } else if (ultima_accion == 0) {
                OnKeyboardDown('x', 0, 0);
            }
        }
    }
}

void MundoCliente::OnKeyboardDown(unsigned char key, int x, int y)
{
    if (key == 27) exit(0); // Cerrar limpiamente con ESC

    if (fd_fifo_comandos >= 0) {
        char cad[100];
        sprintf(cad, "%c", key);
        write(fd_fifo_comandos, cad, sizeof(cad));
    }
}


void MundoCliente::Init()
{
    puntos1 = 0;
    puntos2 = 0;

    // 1. Abrir FIFO de estado en modo lectura (creada por el servidor)
    fd_fifo_estado = open(FIFO_ESTADO, O_RDONLY);
    if (fd_fifo_estado < 0) {
        perror("[CLIENTE] Error al abrir FIFO_ESTADO (¿Arrancaste el servidor primero?)");
    }

    // 2. Crear FIFO de comandos y abrirla en modo escritura
    unlink(FIFO_COMANDOS);
    if (mkfifo(FIFO_COMANDOS, 0666) < 0) {
        perror("[CLIENTE] Error al crear FIFO_COMANDOS");
    }
    fd_fifo_comandos = open(FIFO_COMANDOS, O_WRONLY);
    if (fd_fifo_comandos < 0) {
        perror("[CLIENTE] Error al abrir FIFO_COMANDOS");
    }

    // 3. Archivo Proyectado en Memoria para el Bot
    int fd_mem = open("/tmp/memoria_tenis", O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (fd_mem < 0) {
        perror("[CLIENTE] Error al crear/abrir el archivo proyectado");
    } else {
        if (ftruncate(fd_mem, sizeof(DatosMemCompartida)) == -1) {
            perror("[CLIENTE] Error en ftruncate");
            close(fd_mem);
        } else {
            pMemCompartida = (DatosMemCompartida*) mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd_mem, 0);
            if (pMemCompartida == MAP_FAILED) {
                perror("[CLIENTE] Error en mmap");
                pMemCompartida = nullptr;
            } else {
                pMemCompartida->accion = 0;
            }
            close(fd_mem);
        }
    }

    // Inicialización visual de paredes y elementos
    Plano p;
    p.x1 = -7; p.y1 = -5;
    p.x2 = 7;  p.y2 = -5;
    paredes.push_back(p);

    p.x1 = -7; p.y1 = 5;
    p.x2 = 7;  p.y2 = 5;
    paredes.push_back(p);

    fondo_izq.r = 0;
    fondo_izq.x1 = -7; fondo_izq.y1 = -5;
    fondo_izq.x2 = -7; fondo_izq.y2 = 5;

    fondo_dcho.r = 0;
    fondo_dcho.x1 = 7; fondo_dcho.y1 = -5;
    fondo_dcho.x2 = 7; fondo_dcho.y2 = 5;

    jugador1.g = 0;
    jugador1.x1 = -6; jugador1.y1 = -1;
    jugador1.x2 = -6; jugador1.y2 = 1;

    jugador2.g = 0;
    jugador2.x1 = 6; jugador2.y1 = -1;
    jugador2.x2 = 6; jugador2.y2 = 1;

    esfera.centro.x = 0.0f;
    esfera.centro.y = 0.0f;
}
