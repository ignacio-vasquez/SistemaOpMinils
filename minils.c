#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    ORDEN_NOMBRE = 0,
    ORDEN_TAMANO = 1
} TipoOrden;

typedef struct {
    int recursivo;
    char tipo;              /* 0 = todos, 'f', 'd', 'l' */
    int tiene_min_tamano;
    unsigned long long min_tamano;
    TipoOrden orden;
    const char *ruta;
} Opciones;

static void mostrar_ayuda(const char *prog) {
    printf("Uso: %s [--recursivo] [--tipo f|d|l] [--min-tamano N] [--orden nombre|tamano] RUTA\n", prog);
    printf("     %s --ayuda\n\n", prog);
    printf("Opciones:\n");
    printf("  --recursivo           Recorre subdirectorios reales (sin seguir enlaces simbolicos)\n");
    printf("  --tipo f|d|l          Filtra por tipo: f (archivo), d (directorio), l (enlace)\n");
    printf("  --min-tamano N        Muestra entradas con st_size >= N bytes (N >= 0)\n");
    printf("  --orden nombre|tamano Ordena por ruta ascendente (defecto) o tamano descendente\n");
    printf("  --ayuda               Muestra esta ayuda y termina\n");
}

static int parsear_entero_no_negativo(const char *texto, unsigned long long *salida) {
    if (texto == NULL || texto[0] == '\0' || texto[0] == '-') {
        return -1;
    }
    errno = 0;
    char *fin = NULL;
    unsigned long long val = strtoull(texto, &fin, 10);
    if (errno != 0 || fin == texto || *fin != '\0') {
        return -1;
    }
    *salida = val;
    return 0;
}

static int parsear_argumentos(int argc, char *argv[], Opciones *opts) {
    opts->recursivo = 0;
    opts->tipo = 0;
    opts->tiene_min_tamano = 0;
    opts->min_tamano = 0;
    opts->orden = ORDEN_NOMBRE;
    opts->ruta = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ayuda") == 0) {
            mostrar_ayuda(argv[0]);
            return 1; /* Codigo especial: mostro ayuda y debe salir con 0 */
        } else if (strcmp(argv[i], "--recursivo") == 0) {
            opts->recursivo = 1;
        } else if (strcmp(argv[i], "--tipo") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: falta el argumento para --tipo (use f, d o l)\n");
                return -1;
            }
            i++;
            if (strlen(argv[i]) != 1 ||
                (argv[i][0] != 'f' && argv[i][0] != 'd' && argv[i][0] != 'l')) {
                fprintf(stderr, "Error: tipo invalido '%s' (use f, d o l)\n", argv[i]);
                return -1;
            }
            opts->tipo = argv[i][0];
        } else if (strcmp(argv[i], "--min-tamano") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: falta el argumento para --min-tamano\n");
                return -1;
            }
            i++;
            if (parsear_entero_no_negativo(argv[i], &opts->min_tamano) != 0) {
                fprintf(stderr, "Error: tamano minimo invalido '%s'\n", argv[i]);
                return -1;
            }
            opts->tiene_min_tamano = 1;
        } else if (strcmp(argv[i], "--orden") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: falta el argumento para --orden (use nombre o tamano)\n");
                return -1;
            }
            i++;
            if (strcmp(argv[i], "nombre") == 0) {
                opts->orden = ORDEN_NOMBRE;
            } else if (strcmp(argv[i], "tamano") == 0) {
                opts->orden = ORDEN_TAMANO;
            } else {
                fprintf(stderr, "Error: orden invalido '%s' (use nombre o tamano)\n", argv[i]);
                return -1;
            }
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Error: opcion desconocida '%s'\n", argv[i]);
            return -1;
        } else {
            if (opts->ruta != NULL) {
                fprintf(stderr, "Error: se especifico mas de una ruta ('%s')\n", argv[i]);
                return -1;
            }
            opts->ruta = argv[i];
        }
    }

    if (opts->ruta == NULL) {
        fprintf(stderr, "Error: debe indicar una RUTA\n");
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    Opciones opts;
    int res = parsear_argumentos(argc, argv, &opts);
    if (res == 1) {
        return 0;
    }
    if (res < 0) {
        return 1;
    }

    /* Prueba temporal del Paso 1 */
    printf("Paso 1 OK -> ruta='%s', recursivo=%d, tipo=%c, min_tamano=%llu, orden=%s\n",
           opts.ruta,
           opts.recursivo,
           opts.tipo ? opts.tipo : '-',
           opts.min_tamano,
           opts.orden == ORDEN_NOMBRE ? "nombre" : "tamano");

    return 0;
}
