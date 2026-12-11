CMAKE_MINIMUM_REQUIRED(VERSION 3.10)
PROJECT (TENIS)

INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/include)

SET(COMMON_SRCS
    src/Esfera.cpp
    src/Plano.cpp
    src/Raqueta.cpp
    src/Vector2D.cpp
    src/Socket.cpp
)


# Nuevo Logger (Práctica 2)
ADD_EXECUTABLE(logger src/logger.cpp)

# Programa bot para la Práctica 3
add_executable(bot src/bot.cpp)
target_include_directories(bot PRIVATE include)

# Ejecutables Servidor y Cliente (Práctica 4 y 5)
ADD_EXECUTABLE(servidor src/servidor.cpp src/MundoServidor.cpp src/Socket.cpp ${COMMON_SRCS})
TARGET_LINK_LIBRARIES(servidor glut GL GLU pthread)

ADD_EXECUTABLE(cliente src/cliente.cpp src/MundoCliente.cpp src/Socket.cpp ${COMMON_SRCS})
TARGET_LINK_LIBRARIES(cliente glut GL GLU)


