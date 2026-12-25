He perdido el README original donde tenia la informacion de las practicas pasadas, no entiendo como ha podido pasar pero aqui voy a hacer el README de las 5 practicas

Practica 1 se trata de tener la base del juego de tenis en c++ funcionando en un solo proceso con opengl y glut, de manera que ahi mismo se hacen los calculos fisicos, las colisiones, las teclas pulsadas y se representa todo por pantalla

Practica 2 se trata de separar el conteo de los puntos en otro proceso independiente llamado logger, de manera que cada vez que hay un punto el juego se lo manda a logger para ir llevandolos aparte. para ello hacemos uso de una fifo
la conexiones internas funcionan de la siguiente manera
tenis tiene una fifo con logger (/tmp/fifo_tenis) con el objetivo de contar los puntos

Practica 3 se trata de añadir un proceso bot para que juegue solo sin tener que darle nosotros al teclado, de manera que lea la posicion de la pelota y mueva la raqueta por su cuenta. para ello hacemos uso de mmap
la conexiones internas funcionan de la siguiente manera
tenis se comunica con bot por mmap logger tiene una fifo con tenis con el objetivo de contar los puntos (practica 2)

Practica 4
se trata de separar tenis en dos procesos independientes mundocliente y mundo servidor, de manera que sea el cliente el que le manda todo los datos de ejecucion (teclas pulsadas) a servidor y sea servidor el que hace todos los calculos fisicos y colisiones para despues representarlo por pantalla y re transmitir los daot a cliente y que tambien se representen en la pantalla de cliente.para ello tenemos que hacer uso de tuberias, strings, y mmap
la conexiones internas funcionan de la siguiente manera
logger tiene una fifo  con servidor con el objetivo de contar los puntos (practica 2)
servidor y cliente tienen dos fifos para comunicarse entre ellos uno coordenada y el otro teclas
cliente se comunica con bot por mmap (Practica pasada)

Practica 5 se trata de pasar la comunicacion entre mundocliente y mundoservidor a sockets tcp para poder ejecutarlos por red y no depender de las fifos locales, manteniendo la misma idea de que cliente manda teclas y servidor hace los calculos fisicos, colisiones y re transmite las coordenadas. para ello hacemos uso de sockets tcp, fifos y mmap
la conexiones internas funcionan de la siguiente manera
logger tiene una fifo con servidor con el objetivo de contar los puntos (practica 2) servidor y cliente se comunican por sockets tcp para mandarse coordenadas y teclas cliente se comunica con bot por mmap (practica pasada)
