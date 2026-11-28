#include "glut.h"
#include "MundoServidor.h"

MundoServidor mundo;

void OnDraw(void);
void OnTimer(int value);
void OnKeyboardDown(unsigned char key, int x, int y);

int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitWindowSize(800, 600);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutCreateWindow("Tenis - SERVIDOR");

    glutDisplayFunc(OnDraw);
    glutTimerFunc(25, OnTimer, 0);
    glutKeyboardFunc(OnKeyboardDown);
    glutSetCursor(GLUT_CURSOR_FULL_CROSSHAIR);

    mundo.InitGL();
    glutMainLoop();

    return 0;   
}

void OnDraw(void)
{
    mundo.OnDraw();
}

void OnTimer(int value)
{
    mundo.OnTimer(value);
    glutTimerFunc(25, OnTimer, 0);
    glutPostRedisplay();
}

void OnKeyboardDown(unsigned char key, int x, int y)
{
    mundo.OnKeyboardDown(key, x, y);
    glutPostRedisplay();
}