# Cross-Fading Implementation - Computación Avanzada

Implementación paralela de cross-fading entre imagen color y escala de grises.

## Estructura del Proyecto

```
├── src/                    # Código fuente
│   ├── crossfade_seq.cpp   # Versión secuencial
│   ├── crossfade_openmp.cpp # Versión OpenMP
│   ├── crossfade_mpi.cpp   # Versión MPI
│   ├── verify_correctness.cpp # Verificación de correctitud
│   ├── stb_image.h         # Librería para cargar imágenes
│   └── stb_image_write.h   # Librería para guardar imágenes
├── scripts/                # Scripts de automatización
│   ├── run_bench.sh        # Benchmark automatizado
│   ├── analyze.py          # Análisis y gráficos
│   └── make_video.sh       # Generación de video
├── images/                 # Directorio para imágenes de prueba
├── results/                # Resultados de benchmarks (generado)
├── frames/                 # Frames generados (generado)
├── Makefile               # Sistema de compilación
├── informe.md             # Reporte del proyecto
└── README.md              # Este archivo
```

## Requisitos del Sistema

- **Compilador C++17**: g++ con soporte OpenMP
- **MPI**: mpicxx y librerías MPI
- **Python 3.8+**: numpy, matplotlib, pandas
- **ffmpeg**: Para generación de video
- **Sistema operativo**: Linux/Windows con shell compatible

## Instalación y Configuración

### 1. Clonar/Descargar el proyecto
```bash
# El proyecto ya está en c:/Users/Windows/Desktop/Tp final c.a
cd "c:/Users/Windows/Desktop/Tp final c.a"
```

### 2. Preparar imágenes de prueba
Coloca tus imágenes de prueba en el directorio `images/`:

```bash
# Crear directorio si no existe
mkdir -p images

# Copiar tus imágenes aquí (formatos soportados: PNG, JPEG, BMP)
# Ejemplos de tamaños requeridos:
# - 800x800 pixels
# - 2000x2000 pixels
# - 5000x5000 pixels
```

### 3. Compilar el proyecto
```bash
make clean
make all
```

Esto generará los ejecutables:
- `crossfade_seq` (versión secuencial)
- `crossfade_openmp` (versión OpenMP)
- `crossfade_mpi` (versión MPI)
- `verify_correctness` (verificación)

## Guía de Uso Paso a Paso

### Paso 1: Preparar imagen de prueba
```bash
# Copia una imagen al directorio images/
# Asegúrate de que sea PNG, JPEG o BMP
cp /ruta/a/tu/imagen.png images/test_image.png
```

### Paso 2: Ejecutar versión secuencial
```bash
./crossfade_seq images/test_image.png
```

Esto generará:
- 96 frames en el directorio `frames/`
- Medidas de tiempo en consola

### Paso 3: Ejecutar versión OpenMP
```bash
# Con 4 threads
./crossfade_openmp images/test_image.png -t 4
```

### Paso 4: Ejecutar versión MPI
```bash
# Con 4 procesos
mpirun -np 4 ./crossfade_mpi images/test_image.png
```

### Paso 5: Verificar correctitud
```bash
./verify_correctness images/test_image.png
```

Deberías ver MSE bajos (< 1.0) para confirmar correctitud.

### Paso 6: Ejecutar benchmark completo
```bash
./scripts/run_bench.sh images/test_image.png
```

Esto ejecutará todas las versiones con diferentes configuraciones y guardará resultados en `results/benchmark_results.csv`.

### Paso 7: Analizar resultados
```bash
python3 scripts/analyze.py results/benchmark_results.csv
```

Generará gráficos de speedup y eficiencia en `results/`.

### Paso 8: Crear video
```bash
./scripts/make_video.sh crossfade_demo 24
```

Creará `crossfade_demo.mp4` desde los frames generados.

## Ejemplo Completo de Prueba

```bash
# 1. Preparar imagen
mkdir -p images
# Copiar imagen de 2000x2000 a images/test_2000.png

# 2. Compilar
make all

# 3. Ejecutar secuencial
./crossfade_seq images/test_2000.png

# 4. Verificar
./verify_correctness images/test_2000.png

# 5. Benchmark completo
./scripts/run_bench.sh images/test_2000.png

# 6. Analizar
python3 scripts/analyze.py results/benchmark_results.csv

# 7. Crear video
./scripts/make_video.sh crossfade_2000x2000 24
```

## Troubleshooting

### Errores de compilación
- **OpenMP no encontrado**: Instalar g++ con OpenMP (`sudo apt install g++` en Ubuntu)
- **MPI no encontrado**: Instalar OpenMPI (`sudo apt install openmpi-bin libopenmpi-dev`)

### Errores de ejecución
- **"Image not found"**: Verificar ruta correcta en `images/`
- **"Frames directory not found"**: Ejecutar una versión primero para generar frames
- **MPI errors**: Verificar que `mpirun` esté disponible

### Errores de Python
```bash
pip install numpy matplotlib pandas
```

## Formatos de Salida

### Archivo CSV de resultados
```csv
version,image_resolution,num_procs_threads,time_total,time_conversion,time_frames
sequential,2000x2000,1,45.67,2.34,41.23
openmp,2000x2000,4,12.45,0.67,10.89
```

### Gráficos generados
- `results/speedup_2000_2000.png`
- `results/efficiency_2000_2000.png`

## Medidas de Rendimiento

- **Speedup**: `T_secuencial / T_paralelo`
- **Eficiencia**: `Speedup / num_procesos`

## Soporte

Para problemas específicos:
1. Verificar que todas las dependencias estén instaladas
2. Comprobar que las imágenes estén en formato soportado
3. Revisar los logs de error en consola
4. Verificar que los directorios `results/` y `frames/` sean escribibles