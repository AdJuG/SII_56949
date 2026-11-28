#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define FIFO_ESTADO "/tmp/fifo_estado_tenis"
#define FIFO_COMANDOS "/tmp/fifo_comandos_tenis"
#define FIFO_LOGGER "/tmp/fifo_tenis"

void* hilo_comandos(void* d)
{
    MundoServidor* p = (MundoServidor*) d;
    p->RecibeComandosJugador();
    return NULL;
}

MundoServidor::MundoServidor()
{
    fd_fifo_logger = -1;
    fd_fifo_estado = -1;
    fd_fifo_comandos = -1;
    Init();
}

MundoServidor::~MundoServidor()
{
    if (fd_fifo_logger >= 0) close(fd_fifo_logger);
    if (fd_fifo_estado >= 0) {
        close(fd_fifo_estado);
        unlink(FIFO_ESTADO); // El servidor creó esta FIFO, el servidor la borra
    }
    if (fd_fifo_comandos >= 0) close(fd_fifo_comandos);
}

void MundoServidor::InitGL()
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

void MundoServidor::OnDraw()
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

void MundoServidor::OnTimer(int value)
{	
    jugador1.Mueve(0.025f);
    jugador2.Mueve(0.025f);
    esfera.Mueve(0.025f);

    for (size_t i = 0; i < paredes.size(); i++)
    {
        paredes[i].Rebota(esfera);
        paredes[i].Rebota(jugador1);
        paredes[i].Rebota(jugador2);
    }

    jugador1.Rebota(esfera);
    jugador2.Rebota(esfera);

    // Punto para el Jugador 2 (pelota rebota en el fondo izquierdo)
    if (fondo_izq.Rebota(esfera))
    {
        esfera.centro.x = 0;
        esfera.centro.y = rand() / (float)RAND_MAX;
        esfera.velocidad.x = 2 + 2 * rand() / (float)RAND_MAX;
        esfera.velocidad.y = 2 + 2 * rand() / (float)RAND_MAX;
        puntos2++;

        struct MensajePunto msg;
        msg.idJugador = 2;
        msg.puntos = puntos2;
        msg.finJuego = (puntos2 >= 3);

        if (fd_fifo_logger >= 0) {
            write(fd_fifo_logger, &msg, sizeof(struct MensajePunto));
        }

        if (puntos2 >= 3) {
            // Enviar último estado antes de salir
            char cad[200];
            sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
                    esfera.centro.x, esfera.centro.y,
                    jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
                    jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
                    puntos1, puntos2);
            if (fd_fifo_estado >= 0) write(fd_fifo_estado, cad, sizeof(cad));
            exit(0);
        }
    }

    // Punto para el Jugador 1 (pelota rebota en el fondo derecho)
    if (fondo_dcho.Rebota(esfera))
    {
        esfera.centro.x = 0;
        esfera.centro.y = rand() / (float)RAND_MAX;
        esfera.velocidad.x = -2 - 2 * rand() / (float)RAND_MAX;
        esfera.velocidad.y = -2 - 2 * rand() / (float)RAND_MAX;
        puntos1++;

        struct MensajePunto msg;
        msg.idJugador = 1;
        msg.puntos = puntos1;
        msg.finJuego = (puntos1 >= 3);

        if (fd_fifo_logger >= 0) {
            write(fd_fifo_logger, &msg, sizeof(struct MensajePunto));
        }

        if (puntos1 >= 3) {
            char cad[200];
            sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
                    esfera.centro.x, esfera.centro.y,
                    jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
                    jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
                    puntos1, puntos2);
            if (fd_fifo_estado >= 0) write(fd_fifo_estado, cad, sizeof(cad));
            exit(0);
        }
    }

    // Enviar estado actual al cliente
    if (fd_fifo_estado >= 0) {
        char cad[200];
        sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
                esfera.centro.x, esfera.centro.y,
                jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
                jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
                puntos1, puntos2);
        write(fd_fifo_estado, cad, sizeof(cad));
    }
}

void MundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
   if (key == 27) exit(0); // Cerrar limpiamente con ESC
   // El control del teclado se gestiona desde el cliente a través del hilo
}

void MundoServidor::RecibeComandosJugador()
{
    while (1) {
        usleep(10);
        char cad[100];
        if (fd_fifo_comandos >= 0) {
            int n = read(fd_fifo_comandos, cad, sizeof(cad));
            if (n > 0) {
                unsigned char key;
                sscanf(cad, "%c", &key);
                if (key == 's') jugador1.velocidad.y = -4;
                if (key == 'w') jugador1.velocidad.y = 4;
                if (key == 'l') jugador2.velocidad.y = -4;
                if (key == 'o') jugador2.velocidad.y = 4;
                if (key == 'x') jugador1.velocidad.y = 0; // Parada enviada por el bot
            }
        }
    }
}

void MundoServidor::Init()
{
    puntos1 = 0;
    puntos2 = 0;

    // 1. FIFO hacia el logger (el logger la crea)
    fd_fifo_logger = open(FIFO_LOGGER, O_WRONLY);
    if (fd_fifo_logger < 0) {
        perror("[SERVIDOR] Aviso: No se pudo abrir la FIFO del logger");
    }

    // 2. FIFO de estado (Servidor -> Cliente): el servidor la crea y abre en escritura
    unlink(FIFO_ESTADO);
    if (mkfifo(FIFO_ESTADO, 0666) < 0) {
        perror("[SERVIDOR] Error al crear FIFO_ESTADO");
    }
    printf("[SERVIDOR] Esperando a que se conecte el cliente...\n");
    fd_fifo_estado = open(FIFO_ESTADO, O_WRONLY);
    if (fd_fifo_estado < 0) {
        perror("[SERVIDOR] Error al abrir FIFO_ESTADO");
    }

    // 3. FIFO de comandos (Cliente -> Servidor): el cliente la crea, el servidor la abre en lectura
    fd_fifo_comandos = open(FIFO_COMANDOS, O_RDONLY);
    if (fd_fifo_comandos < 0) {
        perror("[SERVIDOR] Error al abrir FIFO_COMANDOS");
    }

    // 4. Lanzar el hilo de lectura de comandos
    pthread_create(&thid1, NULL, hilo_comandos, this);

    // Inicialización del escenario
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
    esfera.velocidad.x = 3.0f;
    esfera.velocidad.y = 3.0f;
}
