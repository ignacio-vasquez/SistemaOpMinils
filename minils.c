#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef struct { char *ruta, *destino; struct stat st; char tipo; } Entrada;
typedef struct { Entrada *datos; size_t cantidad, capacidad; } Lista;
typedef struct { int recursivo, por_tamano; char tipo; uintmax_t minimo; } Opciones;
static int errores = 0;

static void error_ruta(const char *ruta) { fprintf(stderr, "minils: %s: %s\n", ruta, strerror(errno)); errores = 1; }
static void *reservar(size_t n) { void *p = malloc(n); if (!p) { perror("minils: memoria"); exit(1); } return p; }
static char *copiar(const char *s) { char *p = strdup(s); if (!p) { perror("minils: memoria"); exit(1); } return p; }
static char tipo_archivo(mode_t m) { return S_ISREG(m) ? 'f' : S_ISDIR(m) ? 'd' : S_ISLNK(m) ? 'l' : 'o'; }
static char *unir(const char *dir, const char *nombre) {
    size_t n = strlen(dir), m = strlen(nombre); int barra = n && dir[n-1] != '/';
    char *ruta = reservar(n + barra + m + 1); memcpy(ruta, dir, n); if (barra) ruta[n++]='/'; memcpy(ruta+n,nombre,m+1); return ruta;
}
/* readlink no agrega '\0': reservamos un byte extra y ampliamos si hace falta. */
static char *leer_destino(const char *ruta) {
    size_t capacidad = 256;
    for (;;) {
        char *p = reservar(capacidad + 1); ssize_t n = readlink(ruta, p, capacidad);
        if (n < 0) { error_ruta(ruta); free(p); return NULL; }
        if ((size_t)n < capacidad) { p[n] = '\0'; return p; }
        free(p); if (capacidad > SIZE_MAX / 2 - 1) { errno=ENAMETOOLONG; error_ruta(ruta); return NULL; } capacidad *= 2;
    }
}
static void agregar(Lista *lista, const char *ruta, const struct stat *st, char tipo) {
    char *destino = NULL;
    if (tipo == 'l' && !(destino = leer_destino(ruta))) return;
    if (lista->cantidad == lista->capacidad) {
        size_t nueva = lista->capacidad ? lista->capacidad * 2 : 32;
        if (nueva < lista->capacidad || nueva > SIZE_MAX / sizeof(Entrada)) { fprintf(stderr,"minils: demasiadas entradas\n"); exit(1); }
        Entrada *p = realloc(lista->datos, nueva * sizeof *p); if (!p) { perror("minils: memoria"); exit(1); } lista->datos=p; lista->capacidad=nueva;
    }
    Entrada *e=&lista->datos[lista->cantidad++]; e->ruta=copiar(ruta); e->destino=destino; e->st=*st; e->tipo=tipo;
}
static void recorrer(const char *, const Opciones *, Lista *);
static void visitar(const char *ruta, const Opciones *op, Lista *lista) {
    struct stat st; if (lstat(ruta, &st) < 0) { error_ruta(ruta); return; }
    char tipo=tipo_archivo(st.st_mode);
    if ((!op->tipo || op->tipo==tipo) && st.st_size >= 0 && (uintmax_t)st.st_size >= op->minimo) agregar(lista,ruta,&st,tipo);
    /* El filtro no decide si se visita el directorio. */
    if (op->recursivo && tipo=='d') recorrer(ruta,op,lista);
}
static void recorrer(const char *ruta, const Opciones *op, Lista *lista) {
    DIR *dir=opendir(ruta); if (!dir) { error_ruta(ruta); return; }
    for (;;) {
        errno=0; struct dirent *ent=readdir(dir);
        if (!ent) { if (errno) error_ruta(ruta); break; }
        if (!strcmp(ent->d_name,".") || !strcmp(ent->d_name,"..")) continue;
        char *hijo=unir(ruta,ent->d_name); visitar(hijo,op,lista); free(hijo);
    }
    if (closedir(dir)<0) error_ruta(ruta);
}
static int comparar_nombre(const void *a,const void *b) { return strcmp(((const Entrada *)a)->ruta,((const Entrada *)b)->ruta); }
static int comparar_tamano(const void *a,const void *b) {
    const Entrada *x=a,*y=b; if (x->st.st_size > y->st.st_size) return -1; if (x->st.st_size < y->st.st_size) return 1; return strcmp(x->ruta,y->ruta);
}
static void mostrar(const Lista *lista) {
    uintmax_t conteo[4]={0}, bytes=0;
    const mode_t bits[]={S_IRUSR,S_IWUSR,S_IXUSR,S_IRGRP,S_IWGRP,S_IXGRP,S_IROTH,S_IWOTH,S_IXOTH};
    puts("TIPO PERMISOS UID GID INODO ENLACES BYTES MODIFICACION RUTA");
    for (size_t i=0;i<lista->cantidad;i++) {
        const Entrada *e=&lista->datos[i]; char permisos[10], fecha[32]="fecha-invalida"; struct tm local;
        for (int j=0;j<9;j++) permisos[j]=(e->st.st_mode & bits[j]) ? "rwxrwxrwx"[j] : '-';
        permisos[9]='\0';
        if (localtime_r(&e->st.st_mtime,&local)) strftime(fecha,sizeof fecha,"%Y-%m-%d %H:%M:%S",&local);
        printf("%c %s %ju %ju %ju %ju %jd %s %s",e->tipo,permisos,(uintmax_t)e->st.st_uid,(uintmax_t)e->st.st_gid,(uintmax_t)e->st.st_ino,(uintmax_t)e->st.st_nlink,(intmax_t)e->st.st_size,fecha,e->ruta);
        if (e->tipo=='l') printf(" -> %s",e->destino);
        putchar('\n');
        int indice=e->tipo=='f'?0:e->tipo=='d'?1:e->tipo=='l'?2:3; conteo[indice]++; if (e->tipo=='f') bytes+=(uintmax_t)e->st.st_size;
    }
    printf("\nResumen:\nEntradas mostradas: %zu\nArchivos regulares: %ju\nDirectorios: %ju\nEnlaces simbolicos: %ju\nOtros: %ju\nBytes de archivos regulares: %ju\n",lista->cantidad,conteo[0],conteo[1],conteo[2],conteo[3],bytes);
}
static void ayuda(void) {
    puts("Uso: ./minils [--recursivo] [--tipo f|d|l] [--min-tamano N]\n"
         "                [--orden nombre|tamano] RUTA\n"
         "     ./minils --ayuda\n\n"
         "Opciones:\n"
         "  --recursivo           Recorre subdirectorios sin seguir enlaces.\n"
         "  --tipo f|d|l          Filtra archivos, directorios o enlaces.\n"
         "  --min-tamano N        Filtra entradas de al menos N bytes.\n"
         "  --orden nombre|tamano Ordena por ruta o por tamano descendente.\n"
         "  --ayuda               Muestra esta ayuda.");
}
int main(int argc,char **argv) {
    Opciones op={0}; const char *ruta=NULL;
    for (int i=1;i<argc;i++) {
        const char *a=argv[i];
        if (!strcmp(a,"--ayuda") && argc==2) { ayuda(); return 0; }
        if (!strcmp(a,"--recursivo")) op.recursivo=1;
        else if (!strcmp(a,"--tipo") || !strcmp(a,"--orden") || !strcmp(a,"--min-tamano")) {
            if (++i>=argc) { fprintf(stderr,"minils: falta argumento para %s\n",a); return 2; } const char *v=argv[i];
            if (!strcmp(a,"--tipo")) { if (strlen(v)!=1 || !strchr("fdl",v[0])) { fprintf(stderr,"minils: tipo invalido: %s\n",v); return 2; } op.tipo=v[0]; }
            else if (!strcmp(a,"--orden")) { if (strcmp(v,"nombre") && strcmp(v,"tamano")) { fprintf(stderr,"minils: orden invalido: %s\n",v); return 2; } op.por_tamano=!strcmp(v,"tamano"); }
            else { if (!*v || strspn(v,"0123456789")!=strlen(v)) { fprintf(stderr,"minils: tamano invalido: %s\n",v); return 2; } errno=0; char *fin; op.minimo=strtoumax(v,&fin,10); if (errno==ERANGE || *fin) { fprintf(stderr,"minils: tamano invalido: %s\n",v); return 2; } }
        } else if (a[0]=='-') { fprintf(stderr,"minils: opcion desconocida: %s\n",a); return 2; }
        else if (ruta) { fprintf(stderr,"minils: indique una sola ruta\n"); return 2; } else ruta=a;
    }
    if (!ruta) { fprintf(stderr,"minils: falta la ruta\n"); ayuda(); return 2; }
    struct stat st; if (lstat(ruta,&st)<0) { error_ruta(ruta); return 1; }
    Lista lista={0}; if (S_ISDIR(st.st_mode)) recorrer(ruta,&op,&lista); else visitar(ruta,&op,&lista);
    if (lista.cantidad>1) qsort(lista.datos,lista.cantidad,sizeof *lista.datos,op.por_tamano?comparar_tamano:comparar_nombre);
    mostrar(&lista); for (size_t i=0;i<lista.cantidad;i++) { free(lista.datos[i].ruta); free(lista.datos[i].destino); } free(lista.datos);
    return errores ? 1 : 0;
}
