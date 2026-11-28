He perdido el README original donde tenia la informacio de las practicas pasadas, no entiendo como ha podido pasar pero aqui voy hacer el README de la practica 4 

27/11/2026
Practica 4
se trata de separar tenis en dos procesos independientes mundocliente y mundo servidor, de manera que sea el cliente el que le manda todo los datos de ejecucion (teclas pulsadas) a servidor y sea servidor el que hace todos los calculos fisicos y colisiones para despues representarlo por pantalla y re transmitir los daot a cliente y que tambien se representen en la pantalla de cliente.para ello tenemos que hacer uso de tuberias, strings, y mmap

la conexiones internas funcionan de la siguiente manera

logger tiene una fifo  con servidor con el objetivo de contar los puntos (practica 2)
servidor y cliente tienen dos fifos para comunicarse entre ellos uno coordenada y el otro teclas
cliente se comunica con bot por mmap (Practica pasada)

