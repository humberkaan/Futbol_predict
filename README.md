# Futbol_predict

A football simulator written in C++, with match reports in Python. It simulates each fixture 10,000 times and compares the most likely outcome (home win, draw or away win) with the actual result.

AI used for support: OpenAI ChatGPT Codex: Astra 6.2 and Sol 6.2

## How it works

The simulator uses each club’s scoring and defensive record in its own league and season. It estimates how many goals each team might score against its opponent, then samples 10,000 scorelines to estimate the chance of each outcome. All fixtures are simulated on neutral ground.

For a season review, choose La Liga or the Premier League. The program works through the latest season in the CSV one date at a time. It makes every prediction for a date before adding that day’s results to the team records.

## Run a season review

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic simulador.cpp -o simulador
./simulador --comparar
```

Choose `1` for La Liga or `2` for the Premier League. After compiling, use Python 3 and Matplotlib to generate the chart for either league and open its match report:

```sh
python3 histograma.py
```

To browse the saved charts on macOS, run `open histogramas/`.

## How often did the model pick the right outcome?

Through November 30, 2026, the model picked the correct outcome in **63 of 127 La Liga fixtures** and **47 of 110 Premier League fixtures**. The chart covers fixtures with a prediction. Another 12 La Liga and 10 Premier League fixtures had insufficient prior data.

![Correct and incorrect outcome predictions. La Liga 49.61% correct, Premier League 42.73% correct.](histogramas/aciertos_por_liga.png)

## Español

Simulador de fútbol en C++ con informes por liga en Python. Simula 10,000 veces cada cruce y compara el desenlace más probable (victoria local, empate o victoria visitante) con el resultado real.

IA usada de apoyo: OpenIA ChatGPT Codex, Astra 6.2 y Sol 6.2

## Ejecutar desde la terminal

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic simulador.cpp -o simulador
./simulador
```

### Abrir los histogramas

Con el simulador compilado y Matplotlib instalado, ejecuta desde la carpeta del proyecto:

```sh
python3 histograma.py
```

Elige `1` para La Liga o `2` para la Premier League. Se abrirá el informe con la gráfica y los resultados de cada partido. Para ver las imágenes ya guardadas en tu Mac, ejecuta `open histogramas/`.

## Base de clubes

[datos/clubes.csv](datos/clubes.csv) contiene 2,159 marcadores. De ellos, 1,900 corresponden a cinco temporadas históricas y 259 a la temporada 2026/27 de la Premier League y La Liga. Cada fila incluye la competición y temporada, la fecha, los clubes local y visitante y sus goles. El modelo calcula PJ, GF y GC con los partidos del club en la temporada elegida. Para la temporada 2026/27, el corte es el 30 de noviembre de 2026. [Fuente de los datos](https://football-data.co.uk/downloadm.php).

## Comparar las simulaciones con los resultados reales

```sh
./simulador --comparar
```

Elige `1` para La Liga (España) o `2` para la Premier League. El programa selecciona la temporada más reciente de esa liga en el CSV y recorre sus partidos en orden de fecha. Simula cada cruce con los partidos de días anteriores de la misma liga y temporada. Una vez terminadas las predicciones del día, incorpora sus marcadores reales. Omite los encuentros donde algún club todavía carece de historial o la liga aún no registra goles.

Cada línea muestra los goles esperados, las probabilidades de victoria local, empate y victoria visitante, el desenlace más probable y el marcador real. Un acierto significa que el desenlace de mayor probabilidad coincide con el observado. Si dos desenlaces comparten la probabilidad máxima, el partido cuenta como evaluado sin acierto. El error absoluto medio compara los goles esperados con los reales por equipo.

### Resultados con el CSV del 30 de noviembre de 2026

| Liga 2026/27 | Partidos en el CSV | Sin pronóstico | Evaluados | Aciertos | Errores | Promedio de aciertos |
|---|---:|---:|---:|---:|---:|---:|
| La Liga | 139 | 12 | 127 | 63 | 64 | 49.61 % |
| Premier League | 120 | 10 | 110 | 47 | 63 | 42.73 % |

El promedio es `100 × aciertos / partidos evaluados`. Por ejemplo, en La Liga hubo 63 aciertos en 127 pronósticos. El error absoluto medio que también imprime la terminal se expresa en goles por equipo (0.97 en La Liga y 0.98 en la Premier League).

Las barras de cada gráfica cuentan los pronósticos y los resultados reales por tipo de desenlace. Para comprobar si coincidieron en el mismo partido, consulta la tabla del informe.

![La Liga 2026/27. Victorias locales, empates y victorias visitantes pronosticadas y observadas.](histogramas/histograma_la_liga.png)

![Premier League 2026/27. Victorias locales, empates y victorias visitantes pronosticadas y observadas.](histogramas/histograma_premier.png)

### Informe por partido

Después de compilar el simulador, ejecuta el informe con Python 3 y Matplotlib. Si necesitas instalar Matplotlib, usa `python3 -m pip install matplotlib` en tu entorno de Python.

```sh
python3 histograma.py
```

Elige la liga. Se abrirá un informe HTML con una fila por cada partido, incluidos los que carecen de pronóstico. La tabla muestra los goles esperados y el marcador final, las tres probabilidades y si el pronóstico acertó el desenlace. Al pie aparece el promedio de aciertos. La gráfica cuenta las victorias locales, empates y victorias visitantes pronosticadas y observadas en los mismos partidos evaluados.

Para generar los archivos sin abrir el navegador, usa `python3 histograma.py --sin-abrir`. Los informes HTML se guardan en la raíz del repositorio y sus gráficas en `histogramas/`. [Informe de La Liga](histograma_la_liga.html) · [Informe de la Premier League](histograma_premier.html)

## Repetir el último partido

[datos/clubes_prueba.csv](datos/clubes_prueba.csv) contiene 2,158 partidos. Excluye el Espanyol–Getafe del 30 de noviembre de 2026. El marcador final fue 0–0. La base usa el nombre `Espanol`. [Resultados de La Liga](https://www.theguardian.com/football/laligafootball/results)

```sh
./simulador datos/clubes_prueba.csv
```

Elige `7`, `5`, `7` y `2` para simular el partido en el menú. Con semilla 42, las probabilidades son 48.41 % de victoria local, 31.57 % de empate y 20.02 % de victoria visitante.

## Cómo funciona

1. Cada equipo tiene partidos jugados (PJ), goles a favor (GF), goles en contra (GC) y promedio de goles por equipo y partido de su competición (μ).
2. El programa calcula los goles esperados (λ) de cada equipo a partir de su ataque y de los goles que suele recibir el rival.
3. Poisson genera un número entero de goles para cada equipo de forma independiente. Monte Carlo repite el partido y cuenta los resultados.

## Ecuaciones

### 1. Ataque y defensa de cada equipo

```text
Ataque  = (GF + 5 × μ) / [(PJ + 5) × μ]
Defensa = (GC + 5 × μ) / [(PJ + 5) × μ]
```

| Variable | Qué significa |
|---|---|
| PJ | Partidos que jugó el equipo en el período analizado. |
| GF y GC | Goles que el equipo anotó (GF) y recibió (GC) en esos partidos. |
| μ | Promedio de goles por equipo y partido en esa competición. Se dividen los goles totales de la competición entre el doble del número de partidos, porque en cada partido participan dos equipos. |
| 5 | Peso del ajuste. El modelo añade el equivalente a cinco partidos con rendimiento promedio para reducir el peso de muestras pequeñas. |
| Ataque y Defensa | Índices respecto al promedio de la competición. Un ataque de 1.20 significa que el equipo anota un 20 % más que el promedio tras el ajuste. Una defensa de 0.80 significa que recibe un 20 % menos. |

### 2. Goles esperados en el enfrentamiento

```text
λA = 1.35 × ataque A × defensa B
λB = 1.35 × ataque B × defensa A
```

- **A y B** son los equipos que se enfrentan. Para estimar los goles de A se combinan el ataque de A y la defensa de B. Para B se invierten los papeles.
- **1.35** es el promedio de goles por equipo que el prototipo toma como referencia para un partido en campo neutral.
- **λA y λB** son los goles que el modelo espera que anote cada equipo en ese cruce. En el código se llaman `lambda_a` y `lambda_b`.

### 3. Probabilidad de anotar una cantidad exacta de goles

$$
P(G=k)=\frac{e^{-\lambda}\lambda^k}{k!}
$$

- **G** representa cuántos goles anota el equipo. **k** es la cantidad que queremos evaluar. Por ejemplo, **P(G = 2)** es la probabilidad de que anote exactamente dos goles.
- **λ** es el valor del paso anterior para el equipo elegido, **λA** o **λB**.
- **e** es la base del logaritmo natural, aproximadamente 2.71828. **k!** es el factorial de k. Por ejemplo, 3! = 3 × 2 × 1 = 6 y 0! = 1.

### 4. Probabilidad de victoria o empate con Monte Carlo

```text
Porcentaje estimado del resultado = 100 × n / N
```

- **n** es el número de simulaciones en las que ocurrió el resultado elegido (victoria de A, empate o victoria de B).
- **N** es el total de partidos simulados. El programa usa 10,000.
