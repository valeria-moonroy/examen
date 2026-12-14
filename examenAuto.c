#include <stdio.h> // Para leer archivos y mostrar mensajes
#include <string.h>// Para quitar el salto de línea de la ruta

#define MAX_APERTURAS 1024  // Máximo de símbolos abiertos que puedo guardar
#define ROJO "\033[1;31m"  // Pone en rojo el mensaje del error
#define RESTABLECER "\033[0m"  // Regresa al color normal

// Guarda un símbolo abierto y el lugar donde apareció
typedef struct {
    int simbolo; // Símbolo como '(', '[' o '{'
    int linea; // Línea donde se abrió
    int columna;  // Posición dentro de esa línea
} Apertura;
// Indica qué parte del archivo se está leyendo
typedef enum {
    CODIGO,   // Código que se revisa.
    COMENTARIO_LINEA,// Comentario que empieza con //.
    COMENTARIO_BLOQUE, // Comentario que puede ocupar varias líneas.
    TEXTO  // Texto entre comillas simples o dobles
} Estado;

/*
 * Busca el símbolo de cierre que corresponde a una apertura
 * Recibe un carácter
 * me devuelve ')', ']' o '}', o 0 si el carácter no es una apertura
 */
int cierre_de(int simbolo)
{
    switch (simbolo) {
        case '(': return ')';
        case '[': return ']';
        case '{': return '}';
        default:  return 0;
    }
}
// Recibe el archivo abierto y lo muestra con números de línea
// Devuelve 0 si pudo leerlo o 2 si falló la lectura
int mostrar_codigo(FILE *archivo)
{
    int linea = 1;
    int inicio_de_linea = 1;
    int c;

    while ((c = fgetc(archivo)) != EOF) {
        if (inicio_de_linea) {
            printf("%3d | ", linea);
        }

        putchar(c);
        inicio_de_linea = c == '\n';

        if (inicio_de_linea) {
            linea++;
        }
    }

    if (!inicio_de_linea) {
        putchar('\n');
    }

    return ferror(archivo) ? 2 : 0;
}
// Recibe el archivo, la línea y la columna del error
// Muestra esa línea y pone un ^ rojo donde está el error
// No devuelve ningún valor
void marcar_linea(FILE *archivo, int linea, int columna)
{
    rewind(archivo);

    int c;
    int actual = 1;

    while (actual < linea && (c = fgetc(archivo)) != EOF) {
        if (c == '\n') {
            actual++;
        }
    }

    while ((c = fgetc(archivo)) != EOF && c != '\n') {
        putchar(c == '\t' ? ' ' : c);
    }

    putchar('\n');
    printf("%*s" ROJO "^\n" RESTABLECER, columna - 1, "");
    printf(ROJO "Error en línea %d, columna %d\n" RESTABLECER, linea, columna);
}
// Recibe el archivo abierto y revisa si falta o sobra algún símbolo.
// Revisa paréntesis, llaves, corchetes, comillas y comentarios.
// Devuelve 0 si todo lo que revisó está bien, 1 si encontró un error
// o 2 si no pudo terminar la revisión.
int revisar_codigo(FILE *archivo)
{
    int linea = 1;
    int columna = 0;
    int c;
    Apertura pila[MAX_APERTURAS];
    int cantidad = 0;
    Estado estado = CODIGO;
    int anterior = 0;
    int linea_comentario = 0;
    int columna_comentario = 0;
    int comilla = 0;
    int escape = 0;
    int linea_comilla = 0;
    int columna_comilla = 0;

    while ((c = fgetc(archivo)) != EOF) {
        columna++;

        if (estado == COMENTARIO_BLOQUE) {
            if (anterior == '*' && c == '/') {
                estado = CODIGO;
            }

            if (c == '\n') {
                linea++;
                columna = 0;
            }

            anterior = c;
            continue;
        }
                if (estado == TEXTO) {
            if (escape) {
                escape = 0;
            } else if (c == '\\') {
                escape = 1;
            } else if (c == comilla) {
                estado = CODIGO;
            } else if (c == '\n') {
                puts("Falta cerrar la comilla.");
                marcar_linea(archivo, linea_comilla, columna_comilla);
                return 1;
            }

            if (c == '\n') {
                linea++;
                columna = 0;
            }

            continue;
        }

        if (c == '"' || c == '\'') {
            estado = TEXTO;
            comilla = c;
            escape = 0;
            linea_comilla = linea;
            columna_comilla = columna;
            continue;
        }

        if (c == '/') {
            int siguiente = fgetc(archivo);

            if (siguiente == '/') {
                do {
                    c = fgetc(archivo);
                } while (c != '\n' && c != EOF);
            } else if (siguiente == '*') {
                estado = COMENTARIO_BLOQUE;
                anterior = 0;
                linea_comentario = linea;
                columna_comentario = columna;
                columna++;
                continue;
            } else if (siguiente != EOF) {
                ungetc(siguiente, archivo);
            }
        }

        if (cierre_de(c) != 0) {
            if (cantidad == MAX_APERTURAS) {
                Apertura ultima = pila[cantidad - 1];
                fprintf(stderr, "Límite de aperturas en la línea %d.\n",
                        ultima.linea);
                return 2;
            }

            pila[cantidad++] = (Apertura){c, linea, columna};
        } else if (c == ')' || c == ']' || c == '}') {
            if (cantidad == 0 ||
                cierre_de(pila[cantidad - 1].simbolo) != c) {
                printf("Cierre inesperado: '%c'.\n", c);
                marcar_linea(archivo, linea, columna);
                return 1;
            }

            cantidad--;
        }

        if (c == '\n') {
            linea++;
            columna = 0;
        }
    }

    if (ferror(archivo)) {
        fprintf(stderr, "Error de lectura en la línea %d tras %d caracteres.\n",
                linea, columna);
        return 2;
    }

    if (estado == COMENTARIO_BLOQUE) {
        puts("Falta cerrar el comentario con */.");
        marcar_linea(archivo, linea_comentario, columna_comentario);
        return 1;
    }
        if (estado == TEXTO) {
        puts("Falta cerrar la comilla.");
        marcar_linea(archivo, linea_comilla, columna_comilla);
        return 1;
    }

    if (cantidad > 0) {
        Apertura ultima = pila[cantidad - 1];
        printf("Falta '%c' para cerrar '%c'.\n",
               cierre_de(ultima.simbolo), ultima.simbolo);
        marcar_linea(archivo, ultima.linea, ultima.columna);
        return 1;
    }

    return 0;
}
// Pide la ruta del archivo en la terminal y muestra el resultado.
// Devuelve 0 si pasó la revisión, 1 si encontró un error
// o 2 si no pudo completar la revisión.
int main(void)
{
    char ruta[4096];

    printf("Escribe el nombre o la ruta del archivo: ");
    fflush(stdout);

    if (fgets(ruta, sizeof ruta, stdin) == NULL) {
        fprintf(stderr, "No se pudo leer la ruta.\n");
        return 2;
    }

    ruta[strcspn(ruta, "\n")] = '\0';
        if (ruta[0] == '\0') {
        fprintf(stderr, "Escribe el nombre o la ruta del archivo.\n");
        return 2;
    }

    FILE *archivo = fopen(ruta, "r");
    if (archivo == NULL) {
        perror(ruta);
        return 2;
    }

    if (mostrar_codigo(archivo) != 0 || fseek(archivo, 0, SEEK_SET) != 0) {
        fprintf(stderr, "No se pudo leer el archivo completo.\n");
        fclose(archivo);
        return 2;
    }

    int resultado = revisar_codigo(archivo);
    fclose(archivo);

    if (resultado == 0) {
        puts("Código correcto.");
    } else if (resultado == 1) {
        puts(ROJO "Código incorrecto." RESTABLECER);
    }

    return resultado;
}
