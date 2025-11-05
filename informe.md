# Informe: Implementación de Cross-Fading Paralelo

## Computación Avanzada - Trabajo Práctico Final

**Fecha:** $(date +%Y-%m-%d)  
**Autor:** [Tu Nombre]  
**Materia:** Computación Avanzada  
**Institución:** UADER  

---

## 1. Introducción

Este trabajo implementa un sistema de cross-fading entre una imagen color y su versión en escala de grises, generando un video de 4 segundos a 24 fps (96 frames totales). Se desarrollaron tres versiones del programa:

- **Versión Secuencial**: Implementación básica sin paralelización
- **Versión OpenMP**: Paralelización usando memoria compartida
- **Versión MPI**: Paralelización usando memoria distribuida

El objetivo es comparar el rendimiento de las diferentes aproximaciones y medir speedup y eficiencia.

---

## 2. Diseño y Arquitectura

### 2.1 Algoritmo de Cross-Fading

El cross-fading se implementa mediante interpolación lineal entre la imagen original y su versión en escala de grises:

```
frame_i = (1 - α_i) × imagen_color + α_i × imagen_gris
```

Donde:
- `α_i = i / 95` para i ∈ [0, 95]
- La conversión a escala de grises usa la fórmula de luminancia: `0.299*R + 0.587*G + 0.114*B`

### 2.2 Estrategias de Paralelización

#### OpenMP (Memoria Compartida)
- **Conversión a gris**: Paralelización por píxeles usando `#pragma omp parallel for`
- **Generación de frames**: Paralelización por frames, cada thread genera un frame completo
- **Parámetro**: Número de threads configurable con `-t NTHREADS`

#### MPI (Memoria Distribuida)
- **Distribución de datos**: Proceso 0 lee la imagen y la reparte a todos los procesos
- **Conversión a gris**: Cada proceso convierte un bloque de filas asignado
- **Generación de frames**: Cada proceso genera sus filas para cada frame
- **Recolección**: Proceso 0 reúne los resultados y escribe los frames

### 2.3 Estructuras de Datos

```cpp
struct Image {
    int width, height, channels;
    std::vector<unsigned char> data;
};
```

### 2.4 Medición de Rendimiento

Se miden los siguientes tiempos usando `std::chrono`:
- **Lectura**: Tiempo de carga de imagen desde disco
- **Conversión**: Tiempo de transformación a escala de grises
- **Frames**: Tiempo de generación de los 96 frames
- **Escritura**: Tiempo de guardado de frames a disco

**Fórmulas de Speedup y Eficiencia:**

```
Speedup = Tiempo_Secuencial / Tiempo_Paralelo
Eficiencia = Speedup / Número_de_Procesos
```

---

## 3. Implementación

### 3.1 Dependencias

- **Librerías**: stb_image.h, stb_image_write.h (single-header, sin dependencias externas)
- **Compiladores**:
  - g++ con soporte OpenMP para versiones secuencial y OpenMP
  - mpicxx para versión MPI
- **Sistema**: Compatible con Linux/Windows con MPI instalado

### 3.2 Compilación

```bash
make all  # Compila las tres versiones
```

### 3.3 Ejecución

```bash
# Versión secuencial
./crossfade_seq imagen.png

# Versión OpenMP (4 threads)
./crossfade_openmp imagen.png -t 4

# Versión MPI (4 procesos)
mpirun -np 4 ./crossfade_mpi imagen.png
```

### 3.4 Verificación de Correctitud

Se implementa un programa de verificación que calcula el MSE (Mean Squared Error) entre:
- Frame 0 y imagen original (debe ser ≈ 0)
- Frame 95 y versión en escala de grises (debe ser ≈ 0)
- Frame intermedio y valor esperado teórico

---

## 4. Resultados Experimentales

### 4.1 Configuración de Pruebas

**Imágenes de prueba:**
- 800×800 píxeles
- 2000×2000 píxeles
- 5000×5000 píxeles

**Configuraciones paralelas:**
- OpenMP: 1, 2, 4, 8 threads
- MPI: 1, 2, 4, 8 procesos

### 4.2 Tiempos de Ejecución

| Resolución | Versión | Procesos | Tiempo Total (s) | Speedup | Eficiencia |
|------------|---------|----------|------------------|---------|------------|
| 800×800   | Secuencial | 1 | [tiempo] | 1.00 | - |
| 800×800   | OpenMP | 4 | [tiempo] | [speedup] | [eficiencia] |
| 800×800   | MPI | 4 | [tiempo] | [speedup] | [eficiencia] |
| ... | ... | ... | ... | ... | ... |

### 4.3 Gráficos de Rendimiento

#### Speedup vs Número de Procesos/Threads

![Speedup 800x800](results/speedup_800_800.png)
![Speedup 2000x2000](results/speedup_2000_2000.png)
![Speedup 5000x5000](results/speedup_5000_5000.png)

#### Eficiencia vs Número de Procesos/Threads

![Eficiencia 800x800](results/efficiency_800_800.png)
![Eficiencia 2000x2000](results/efficiency_2000_2000.png)
![Eficiencia 5000x5000](results/efficiency_5000_5000.png)

---

## 5. Análisis de Resultados

### 5.1 Speedup Obtenido

[Analizar los gráficos generados. Comentar sobre:
- Comportamiento del speedup con diferentes resoluciones
- Escalabilidad de OpenMP vs MPI
- Efectos del overhead de comunicación en MPI
- Limitaciones por I/O de disco]

### 5.2 Eficiencia

[Analizar la eficiencia obtenida:
- Valores cercanos a 1.0 indican buena escalabilidad
- Degradación con mayor número de procesos/threads
- Comparación entre OpenMP y MPI]

### 5.3 Factores que Afectan el Rendimiento

1. **Computación vs Comunicación**: Para imágenes pequeñas, el overhead de MPI puede superar las ganancias
2. **I/O Limitado**: La escritura de 96 frames puede convertirse en bottleneck
3. **Cache Memory**: Efectos de locality en acceso a memoria
4. **Load Balancing**: Distribución equitativa del trabajo entre procesos/threads

---

## 6. Verificación de Correctitud

Los resultados de verificación muestran MSE bajos (< 1.0) para todos los frames críticos:

- MSE(frame_000, imagen_original) = [valor]
- MSE(frame_095, imagen_gris) = [valor]
- MSE(frame_048, esperado_teórico) = [valor]

Esto confirma que la implementación produce los resultados esperados.

---

## 7. Conclusiones

### 7.1 Lecciones Aprendidas

[Reflexionar sobre:
- Importancia del diseño de algoritmos paralelos
- Trade-offs entre diferentes paradigmas de paralelización
- Impacto del I/O en aplicaciones paralelas
- Técnicas de medición de rendimiento]

### 7.2 Recomendaciones

[Basado en los resultados:
- Cuando usar OpenMP vs MPI
- Configuraciones óptimas para diferentes tamaños de problema
- Mejoras posibles en la implementación]

### 7.3 Trabajo Futuro

[Posibles extensiones:
- Optimizaciones adicionales (SIMD, GPU)
- Soporte para más formatos de video
- Paralelización del I/O
- Análisis de energía/consumo]

---

## 8. Comandos Utilizados

### Compilación
```bash
make clean && make all
```

### Ejecución de Benchmarks
```bash
./scripts/run_bench.sh imagen.png
```

### Análisis de Resultados
```bash
python3 scripts/analyze.py results/benchmark_results.csv
```

### Generación de Video
```bash
./scripts/make_video.sh crossfade_4s_24fps 24
```

### Verificación
```bash
make verify_correctness
./verify_correctness imagen.png
```

---

## 9. Referencias

1. [stb Libraries](https://github.com/nothings/stb) - Para carga/guardado de imágenes
2. [OpenMP Documentation](https://www.openmp.org/) - Especificación OpenMP
3. [MPI Standard](https://www.mpi-forum.org/) - Especificación MPI
4. [ffmpeg Documentation](https://ffmpeg.org/) - Para generación de video

---

**Nota:** Los valores numéricos específicos y gráficos deben ser actualizados con los resultados reales de las ejecuciones.