"""Compara los pronósticos con los resultados de la última temporada."""
import argparse
import csv
from collections import Counter
from html import escape
from pathlib import Path
import subprocess
import webbrowser

import matplotlib.pyplot as plt

CARPETA = Path(__file__).resolve().parent
DESENLACES = ("Victoria local", "Empate", "Victoria visitante")


def pronosticos(opcion):
    salida = subprocess.run(
        [str(CARPETA / "simulador"), "--comparar"], cwd=CARPETA,
        input=f"{opcion}\n", text=True, capture_output=True, check=True
    ).stdout
    temporada = next(linea.split("Comparación de ", 1)[1] for linea in salida.splitlines()
                     if "Comparación de " in linea)
    partidos = {}
    for linea in salida.splitlines():
        if linea[:4].isdigit():
            fecha, _, cruce, goles, probabilidades, favorito, _ = linea.split(" | ")
            local, visitante = cruce.split(" - ")
            partidos[fecha, local, visitante] = goles, probabilidades, favorito
    return temporada, partidos


def grafica(temporada, predichos, reales, destino):
    categorias = list(DESENLACES)
    if predichos["Sin favorito único"]:
        categorias.append("Sin favorito único")
    fig, ax = plt.subplots(figsize=(9, 4), constrained_layout=True)
    for offset, serie, etiqueta, color in [
        (-0.2, predichos, "Pronóstico", "#176479"),
        (0.2, reales, "Resultado real", "#cb642d"),
    ]:
        barras = ax.bar([i + offset for i in range(len(categorias))],
                        [serie[c] for c in categorias], width=0.38, label=etiqueta, color=color)
        ax.bar_label(barras, padding=2)
    ax.set_xticks(range(len(categorias)), categorias)
    ax.set(title=f"{temporada} · Partidos con pronóstico", ylabel="Número de partidos")
    ax.margins(y=0.18)
    ax.legend()
    fig.savefig(destino, dpi=150)
    plt.close(fig)


def informe(opcion):
    temporada, predicciones = pronosticos(opcion)
    with (CARPETA / "datos/clubes.csv").open() as archivo:
        partidos = sorted((r for r in csv.DictReader(archivo) if r["competicion_temporada"] == temporada),
                          key=lambda r: (r["fecha"], r["local"]))
    filas = []
    aciertos = 0
    predichos, reales = Counter(), Counter()
    for r in partidos:
        fecha, local, visitante = r["fecha"], r["local"], r["visitante"]
        gl, gv = int(r["goles_local"]), int(r["goles_visitante"])
        real = local if gl > gv else visitante if gl < gv else "Empate"
        clases = {local: DESENLACES[0], "Empate": DESENLACES[1], visitante: DESENLACES[2]}
        datos = predicciones.get((fecha, local, visitante))
        if datos:
            goles, probabilidades, favorito = datos
            coincide = favorito == real
            aciertos += coincide
            evaluacion = "Acierto" if coincide else "Error"
            predichos[clases.get(favorito, favorito)] += 1
            reales[clases[real]] += 1
        else:
            favorito, goles, probabilidades, evaluacion = "Sin historial suficiente", "—", "—", "—"
        valores = [fecha, f"{local} – {visitante}", favorito, real, goles, f"{gl} – {gv}",
                   probabilidades.replace("/", " / "), evaluacion]
        filas.append("<tr>" + "".join(f"<td>{escape(v)}</td>" for v in valores) + "</tr>")

    evaluados = sum(reales.values())
    promedio = f"{100 * aciertos / evaluados:.2f} %" if evaluados else "Sin partidos evaluados"
    resumen = (f"Promedio de aciertos: {promedio} ({aciertos} de {evaluados}). "
               f"Partidos sin pronóstico: {len(partidos) - evaluados}.")
    nombre = "histograma_la_liga" if opcion == "1" else "histograma_premier"
    graficas = CARPETA / "histogramas"
    graficas.mkdir(exist_ok=True)
    imagen = graficas / f"{nombre}.png"
    grafica(temporada, predichos, reales, imagen)
    columnas = ["Fecha", "Partido (local – visitante)", "Pronóstico", "Resultado real",
                "Goles esperados", "Marcador real", "% local / empate / visita", "Evaluación"]
    encabezados = "".join(f"<th>{c}</th>" for c in columnas)
    destino = CARPETA / f"{nombre}.html"
    destino.write_text(f"""<!doctype html><html lang="es"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1"><title>{escape(temporada)}</title>
<style>body{{font:16px system-ui;margin:2rem;color:#19313a}}img{{width:min(100%,900px)}}
section{{overflow-x:auto}}table{{border-collapse:collapse;width:100%}}td,th{{padding:.6rem;text-align:left}}
th{{background:#194b5a;color:white}}tr:nth-child(even){{background:#eff5f6}}</style>
<h1>{escape(temporada)}</h1><img src="{imagen.relative_to(CARPETA).as_posix()}" alt="Frecuencias de pronósticos y resultados reales">
<h2>Comparación de los {len(partidos)} partidos</h2><section><table><thead><tr>{encabezados}</tr></thead>
<tbody>{''.join(filas)}</tbody></table></section><p><strong>{resumen}</strong></p></html>""", encoding="utf-8")
    print(resumen, destino, sep="\n")
    return destino


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sin-abrir", action="store_true", help="Guardar el informe sin abrir el navegador")
    args = parser.parse_args()
    print("1. La Liga (España)\n2. Premier League (Inglaterra)")
    opcion = input("Elige tu liga: ").strip()
    while opcion not in ("1", "2"):
        opcion = input("Escribe 1 o 2: ").strip()
    informe_html = informe(opcion)
    if not args.sin_abrir:
        webbrowser.open(informe_html.as_uri())
