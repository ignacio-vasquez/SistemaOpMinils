# Resultados de pruebas de MiniLS

Escenario: `./minils_pruebas.JLsBtk`, generado con el script suministrado. Las pruebas se ejecutaron como usuario normal. Los metadatos y tamaños de directorios dependen del sistema. En los comandos, una ruta con espacios debe ir entre comillas.

| Caso | Comando | Resultado esperado | Resultado obtenido | Estado |
|---|---|---|---|---|
| Listado básico | `./minils ./minils_pruebas.JLsBtk` | Incluye oculto y entradas inmediatas; excluye . y .. y descendientes | código 0; sin diagnóstico de permisos | Correcta |
| Metadatos y enlaces duros | `./minils ./minils_pruebas.JLsBtk/pequeno.txt` | Datos iguales a lstat; dos enlaces duros | código 0; sin diagnóstico de permisos | Correcta |
| Recursividad y permisos | `./minils --recursivo ./minils_pruebas.JLsBtk` | Incluye sub/nota.txt, informa acceso denegado y retorna error | código 1; diagnóstico de permisos presente | Correcta |
| Filtros combinados | `./minils --recursivo --tipo f --min-tamano 1024 ./minils_pruebas.JLsBtk` | Solo grande.bin; se informa directorio sin acceso | código 1; diagnóstico de permisos presente | Correcta |
| Orden por nombre | `./minils ./minils_pruebas.JLsBtk` | Rutas en orden ascendente por bytes | código 0; sin diagnóstico de permisos | Correcta |
| Orden por tamaño | `./minils --orden tamano ./minils_pruebas.JLsBtk` | Tamaños descendentes y empates por ruta | código 0; sin diagnóstico de permisos | Correcta |
| Enlaces simbólicos | `./minils --tipo l ./minils_pruebas.JLsBtk` | Cuatro enlaces, incluso roto, ciclo y directorio enlazado | código 0; sin diagnóstico de permisos | Correcta |
| No seguir enlaces | `./minils --recursivo ./minils_pruebas.JLsBtk` | No entra en enlaces ni duplica sub/nota.txt | código 1; diagnóstico de permisos presente | Correcta |
| Archivo individual | `./minils "./minils_pruebas.JLsBtk/nombre con espacios.txt"` | Muestra solo el archivo con espacios | código 0; sin diagnóstico de permisos | Correcta |
| Enlace inicial | `./minils ./minils_pruebas.JLsBtk/dir_enlazado` | Muestra el enlace, sin recorrer su destino | código 0; sin diagnóstico de permisos | Correcta |
| Directorio vacío | `./minils ./minils_pruebas.JLsBtk/vacio_dir` | Sin entradas; código cero | código 0; sin diagnóstico de permisos | Correcta |
| Sin coincidencias | `./minils --tipo f --min-tamano 999999999 ./minils_pruebas.JLsBtk` | Sin entradas; código cero | código 0; sin diagnóstico de permisos | Correcta |
| Tamaño inválido | `./minils --min-tamano -1 ./minils_pruebas.JLsBtk` | Rechaza valor negativo | código 1; diagnóstico en stderr | Correcta |
| Opción desconocida | `./minils --inventada ./minils_pruebas.JLsBtk` | Rechaza opción desconocida | código 1; diagnóstico en stderr | Correcta |
| Ruta inexistente | `./minils ./minils_pruebas.JLsBtk/no_existe` | Diagnóstico y código distinto de cero | código 1; sin diagnóstico de permisos | Correcta |
| Resumen | `./minils ./minils_pruebas.JLsBtk` | 13 entradas, 6 archivos, 3 directorios, 4 enlaces y 4124 bytes | código 0; sin diagnóstico de permisos | Correcta |

## Comparación adicional de metadatos

Se comparó la línea completa de `pequeno.txt` con `lstat`: tipo, permisos, UID, GID, i-nodo, enlaces, bytes y fecha local. Resultado: **correcto**. También se consultó `stat` para contrastar los datos.

Salida de MiniLS:

```text
f rw-rw-r-- 1000 1000 1977126 2 7 2026-12-09 13:20:18 ./minils_pruebas.JLsBtk/pequeno.txt
```

## Comprobaciones adicionales en Linux

`D=$(sh preparar_pruebas.sh)` guarda la ruta del nuevo escenario.

| Caso | Comando | Resultado esperado | Resultado obtenido | Estado |
|---|---|---|---|---|
| Tamaño negativo con un espacio al inicio | `./minils --min-tamano ' -1' "$D"` | Rechaza el tamaño | código 1 y diagnóstico en stderr | Correcta |
| Enlace a un directorio con barra final | `./minils --recursivo "$D/dir_enlazado/"` | Muestra el enlace sin entrar en `sub` | Una entrada de tipo `l` con destino `sub`, código 0 | Correcta |
| Enlace roto con varias barras | `./minils --recursivo "$D/roto///"` | Muestra el enlace con su destino textual | Una entrada de tipo `l` con destino `no_existe`, código 0 | Correcta |
| Directorio con barra final | `./minils "$D/"` | Lista las 13 entradas inmediatas | 13 entradas, código 0 | Correcta |
| Archivo regular con barra final | `./minils "$D/pequeno.txt/"` | Informa que la ruta no es un directorio | código 1 y diagnóstico en stderr | Correcta |
