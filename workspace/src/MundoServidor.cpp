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
#include <signal.h>
#include <string>

#define IP_SERVIDOR "127.0.0.1"
#define PUERTO 3500
#define FIFO_LOGGER "/tmp/fifo_tenis"

struct ArgsCliente {
    MundoServidor* mundo;
    int indice;
};

void* hilo_comandos(void* d)
{
    ArgsCliente* a = (ArgsCliente*) d;
    MundoServidor* p = a->mundo;
    int indice = a->indice;
    delete a;

    p->RecibeComandosJugador(indice);
    return NULL;
}

void* hilo_conexiones(void* d)
{
    MundoServidor* p = (MundoServidor*) d;
    p->GestionaConexiones();
    return NULL;
}

MundoServidor::MundoServidor()
{
    fd_fifo_logger = -1;
    Init();
}

MundoServidor::~MundoServidor()
{
    if (fd_fifo_logger >= 0) close(fd_fifo_logger);
    for (size_t i = 0; i < conexiones.size(); i++)
        conexiones[i].Close();
    servidor.Close();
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

void MundoServidor::EnviaEstado()
{
    char cad[200];
    memset(cad, 0, sizeof(cad));
    sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
            esfera.centro.x, esfera.centro.y,
            jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
            jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
            puntos1, puntos2);

    pthread_mutex_lock(&mtx);
    for (size_t i = 0; i < conexiones.size(); i++)
        conexiones[i].Send(cad, sizeof(cad));
    pthread_mutex_unlock(&mtx);
}

void MundoServidor::OnTimer(int value)
{	
    //He añadido para que cuando se inicie servidor espere a ambos clientes ppara que la fisicas empiecen
  
    // Comprobar si ya están los 2 jugadores conectados
    pthread_mutex_lock(&mtx);
    int num_clientes = conexiones.size();
    pthread_mutex_unlock(&mtx);

    if (num_clientes < 2) {
        // Seguimos enviando el estado inicial (pelota quieta en el centro)
        // para que el primer cliente conectado vea la pista mientras espera
        EnviaEstado();
        return;
    }
    
    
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
            EnviaEstado();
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
            EnviaEstado();
            exit(0);
        }
    }

    // Enviar estado actual a los clientes conectados
    EnviaEstado();
}

void MundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
    if (key == 27) exit(0); // Cerrar limpiamente con ESC
}

void MundoServidor::GestionaConexiones()
{
    while (1) {
        Socket cliente = servidor.Accept();   // Bloqueante

        char nombre[100];
        memset(nombre, 0, sizeof(nombre));
        if (cliente.Receive(nombre, sizeof(nombre) - 1) <= 0) {
            usleep(100000);
            continue;
        }

        pthread_mutex_lock(&mtx);
        if (conexiones.size() >= 2) {         // Solo hay dos raquetas
            pthread_mutex_unlock(&mtx);
            printf("[SERVIDOR] Partida llena, rechazado: %s\n", nombre);
            cliente.Close();
            continue;
        }
        conexiones.push_back(cliente);
        nombres.push_back(nombre);
        int indice = conexiones.size() - 1;
        pthread_mutex_unlock(&mtx);

        printf("[SERVIDOR] Cliente %d conectado: %s\n", indice, nombre);

        ArgsCliente* a = new ArgsCliente{this, indice};
        pthread_t th;
        pthread_create(&th, NULL, hilo_comandos, a);
        pthread_detach(th);
    }
}

void MundoServidor::RecibeComandosJugador(int indice)
{
    pthread_mutex_lock(&mtx);
    Socket s = conexiones[indice];
    pthread_mutex_unlock(&mtx);

    // El cliente 0 controla jugador1 y el cliente 1 jugador2
    Raqueta* r = (indice == 0) ? &jugador1 : &jugador2;

    char cad[100];
    while (1) {
        int n = s.Receive(cad, sizeof(cad));
        if (n <= 0) break;
        for (int i = 0; i < n; i++) {
            if (indice == 0) {
                // Solo Jugador 1 (izquierda) acepta W y S
                if (cad[i] == 'w') r->velocidad.y = 4;
                if (cad[i] == 's') r->velocidad.y = -4;
                if (cad[i] == 'x') r->velocidad.y = 0;
            } else if (indice == 1) {
                // Solo Jugador 2 (derecha) acepta O y L
                if (cad[i] == 'o') r->velocidad.y = 4;
                if (cad[i] == 'l') r->velocidad.y = -4;
            }
            
        }
    }
    printf("[SERVIDOR] Cliente %d desconectado\n", indice);
    r->velocidad.y = 0;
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

    // 2. Inicializar servidor de sockets y lanzar hilo de aceptación de clientes
    if (servidor.InitServer((char*)IP_SERVIDOR, PUERTO) < 0) {
        perror("[SERVIDOR] Error al iniciar el servidor de sockets");
    } else {
        printf("[SERVIDOR] Escuchando en %s:%d...\n", IP_SERVIDOR, PUERTO);
        pthread_create(&thid_conexiones, NULL, hilo_conexiones, this);
        pthread_detach(thid_conexiones);
    }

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
