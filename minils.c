#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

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

typedef struct {
    char *ruta;
    char *destino;
    struct stat st;
    char tipo;
} Entrada;

typedef struct {
    Entrada *datos;
    size_t cantidad;
    size_t capacidad;
} ListaEntradas;

static int hubo_error = 0;

static void reportar_error(const char *ruta) {
    fprintf(stderr, "minils: %s: %s\n", ruta, strerror(errno));
    hubo_error = 1;
}

static void *reservar_memoria(size_t bytes) {
    void *ptr = malloc(bytes);
    if (ptr == NULL) {
        perror("minils: memoria");
        exit(1);
    }
    return ptr;
}

static char *duplicar_cadena(const char *texto) {
    size_t len = strlen(texto) + 1;
    char *copia = reservar_memoria(len);
    memcpy(copia, texto, len);
    return copia;
}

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
    while (isspace((unsigned char)*texto)) {
        texto++;
    }
    if (*texto == '\0' || *texto == '-') {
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
            return 1;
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

static char tipo_de_entrada(mode_t modo) {
    if (S_ISREG(modo)) {
        return 'f';
    }
    if (S_ISDIR(modo)) {
        return 'd';
    }
    if (S_ISLNK(modo)) {
        return 'l';
    }
    return 'o';
}

static void formatear_permisos(mode_t modo, char salida[10]) {
    const mode_t mascaras[9] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };
    const char letras[9] = {'r', 'w', 'x', 'r', 'w', 'x', 'r', 'w', 'x'};

    for (int i = 0; i < 9; i++) {
        salida[i] = (modo & mascaras[i]) ? letras[i] : '-';
    }
    salida[9] = '\0';
}

static char *unir_ruta(const char *dir, const char *nombre) {
    size_t len_dir = strlen(dir);
    size_t len_nombre = strlen(nombre);
    int necesita_barra = (len_dir > 0 && dir[len_dir - 1] != '/');
    size_t total = len_dir + (necesita_barra ? 1 : 0) + len_nombre + 1;

    char *completa = reservar_memoria(total);
    if (necesita_barra) {
        snprintf(completa, total, "%s/%s", dir, nombre);
    } else {
        snprintf(completa, total, "%s%s", dir, nombre);
    }
    return completa;
}

static char *leer_destino_enlace(const char *ruta) {
    size_t capacidad = 256;

    while (1) {
        char *buf = reservar_memoria(capacidad + 1);
        ssize_t leidos = readlink(ruta, buf, capacidad);
        if (leidos < 0) {
            reportar_error(ruta);
            free(buf);
            return NULL;
        }
        if ((size_t)leidos < capacidad) {
            buf[leidos] = '\0';
            return buf;
        }
        free(buf);
        capacidad *= 2;
    }
}

static void agregar_entrada(ListaEntradas *lista, const char *ruta,
                            const struct stat *st, char tipo) {
    char *destino = NULL;
    if (tipo == 'l') {
        destino = leer_destino_enlace(ruta);
        if (destino == NULL) {
            return;
        }
    }

    if (lista->cantidad == lista->capacidad) {
        size_t nueva_cap = (lista->capacidad == 0) ? 32 : lista->capacidad * 2;
        Entrada *nuevo = realloc(lista->datos, nueva_cap * sizeof(Entrada));
        if (nuevo == NULL) {
            perror("minils: memoria");
            free(destino);
            exit(1);
        }
        lista->datos = nuevo;
        lista->capacidad = nueva_cap;
    }

    Entrada *e = &lista->datos[lista->cantidad++];
    e->ruta = duplicar_cadena(ruta);
    e->destino = destino;
    e->st = *st;
    e->tipo = tipo;
}

static void recorrer_directorio(const char *ruta, const Opciones *opts, ListaEntradas *lista);

static void visitar_entrada(const char *ruta, const Opciones *opts, ListaEntradas *lista) {
    struct stat st;
    if (lstat(ruta, &st) < 0) {
        reportar_error(ruta);
        return;
    }

    char tipo = tipo_de_entrada(st.st_mode);
    int pasa_tipo = (opts->tipo == 0 || opts->tipo == tipo);
    int pasa_tamano = (!opts->tiene_min_tamano ||
                       (st.st_size >= 0 && (unsigned long long)st.st_size >= opts->min_tamano));

    if (pasa_tipo && pasa_tamano) {
        agregar_entrada(lista, ruta, &st, tipo);
    }

    if (opts->recursivo && tipo == 'd') {
        recorrer_directorio(ruta, opts, lista);
    }
}

static void recorrer_directorio(const char *ruta, const Opciones *opts, ListaEntradas *lista) {
    DIR *dir = opendir(ruta);
    if (dir == NULL) {
        reportar_error(ruta);
        return;
    }

    while (1) {
        errno = 0;
        struct dirent *ent = readdir(dir);
        if (ent == NULL) {
            if (errno != 0) {
                reportar_error(ruta);
            }
            break;
        }

        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }

        char *hijo = unir_ruta(ruta, ent->d_name);
        visitar_entrada(hijo, opts, lista);
        free(hijo);
    }

    if (closedir(dir) < 0) {
        reportar_error(ruta);
    }
}

static int comparar_nombre(const void *a, const void *b) {
    const Entrada *ea = (const Entrada *)a;
    const Entrada *eb = (const Entrada *)b;
    return strcmp(ea->ruta, eb->ruta);
}

static int comparar_tamano(const void *a, const void *b) {
    const Entrada *ea = (const Entrada *)a;
    const Entrada *eb = (const Entrada *)b;

    if (ea->st.st_size > eb->st.st_size) {
        return -1;
    }
    if (ea->st.st_size < eb->st.st_size) {
        return 1;
    }
    return strcmp(ea->ruta, eb->ruta);
}

static void mostrar_resultados(const ListaEntradas *lista) {
    unsigned long long total_reg = 0;
    unsigned long long total_dir = 0;
    unsigned long long total_lnk = 0;
    unsigned long long total_otros = 0;
    unsigned long long bytes_reg = 0;

    printf("%-4s %-9s %6s %6s %10s %7s %10s %-19s %s\n",
           "TIPO", "PERMISOS", "UID", "GID", "INODO", "ENLACES", "BYTES", "MODIFICACION", "RUTA");

    for (size_t i = 0; i < lista->cantidad; i++) {
        const Entrada *e = &lista->datos[i];
        char permisos[10];
        char fecha[32] = "fecha-invalida";
        struct tm local;

        formatear_permisos(e->st.st_mode, permisos);
        if (localtime_r(&e->st.st_mtime, &local) != NULL) {
            strftime(fecha, sizeof(fecha), "%Y-%m-%d %H:%M:%S", &local);
        }

        printf("%-4c %-9s %6llu %6llu %10llu %7llu %10lld %-19s %s",
               e->tipo,
               permisos,
               (unsigned long long)e->st.st_uid,
               (unsigned long long)e->st.st_gid,
               (unsigned long long)e->st.st_ino,
               (unsigned long long)e->st.st_nlink,
               (long long)e->st.st_size,
               fecha,
               e->ruta);

        if (e->tipo == 'l') {
            printf(" -> %s", e->destino);
        }
        putchar('\n');

        if (e->tipo == 'f') {
            total_reg++;
            if (e->st.st_size > 0) {
                bytes_reg += (unsigned long long)e->st.st_size;
            }
        } else if (e->tipo == 'd') {
            total_dir++;
        } else if (e->tipo == 'l') {
            total_lnk++;
        } else {
            total_otros++;
        }
    }

    printf("\nResumen:\n");
    printf("Entradas mostradas: %zu\n", lista->cantidad);
    printf("Archivos regulares: %llu\n", total_reg);
    printf("Directorios: %llu\n", total_dir);
    printf("Enlaces simbolicos: %llu\n", total_lnk);
    printf("Otros: %llu\n", total_otros);
    printf("Bytes de archivos regulares: %llu\n", bytes_reg);
}

static void liberar_lista(ListaEntradas *lista) {
    for (size_t i = 0; i < lista->cantidad; i++) {
        free(lista->datos[i].ruta);
        free(lista->datos[i].destino);
    }
    free(lista->datos);
    lista->datos = NULL;
    lista->cantidad = 0;
    lista->capacidad = 0;
}

static char *quitar_barras_finales(const char *ruta) {
    size_t longitud = strlen(ruta);
    size_t fin = longitud;
    while (fin > 1 && ruta[fin - 1] == '/') {
        fin--;
    }
    if (fin == longitud) {
        return NULL;
    }

    char *copia = reservar_memoria(fin + 1);
    memcpy(copia, ruta, fin);
    copia[fin] = '\0';
    return copia;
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

    // Una barra final puede hacer que lstat siga el enlace de la ruta inicial.
    char *ruta_sin_barras = quitar_barras_finales(opts.ruta);
    const char *ruta_inspeccion = ruta_sin_barras ? ruta_sin_barras : opts.ruta;
    struct stat st_inicial;
    if (lstat(ruta_inspeccion, &st_inicial) < 0) {
        reportar_error(opts.ruta);
        free(ruta_sin_barras);
        return 1;
    }
    if (ruta_sin_barras && !S_ISDIR(st_inicial.st_mode) && !S_ISLNK(st_inicial.st_mode)) {
        errno = ENOTDIR;
        reportar_error(opts.ruta);
        free(ruta_sin_barras);
        return 1;
    }

    ListaEntradas lista = {NULL, 0, 0};
    if (S_ISDIR(st_inicial.st_mode)) {
        recorrer_directorio(opts.ruta, &opts, &lista);
    } else {
        visitar_entrada(ruta_inspeccion, &opts, &lista);
    }
    free(ruta_sin_barras);

    if (lista.cantidad > 1) {
        qsort(lista.datos,
              lista.cantidad,
              sizeof(Entrada),
              (opts.orden == ORDEN_TAMANO) ? comparar_tamano : comparar_nombre);
    }

    mostrar_resultados(&lista);
    liberar_lista(&lista);

    return hubo_error ? 1 : 0;
}
