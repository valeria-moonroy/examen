#include <stdio.h>
#include <string.h>

#define MAX_APERTURAS 1024
#define ROJO "\033[1;31m"
#define RESTABLECER "\033[0m"

typedef struct {
    int simbolo;
    int linea;
    int columna;
} Apertura;

typedef enum {
    CODIGO,
    COMENTARIO_LINEA,
    COMENTARIO_BLOQUE,
    TEXTO
} Estado;