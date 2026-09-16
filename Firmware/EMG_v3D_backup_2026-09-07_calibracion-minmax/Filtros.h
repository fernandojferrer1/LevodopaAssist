#pragma once
#include <Ewma.h>
// ============================================================================
// Filtros.h - Filtros EWMA de la señal
// ============================================================================
// Filtros EWMA (promedio móvil exponencial). El número entre paréntesis es
// "alpha": cuanto más chico, más lento/suave es el filtro (le da menos peso a
// cada muestra nueva y más peso al historial acumulado).

Ewma adcFilter1(0.1);  // Suaviza la señal cruda antes de calcular el valor base (alimenta xn).
Ewma adcFilter2(0.05); // Promedia el nivel de reposo (yyn).
// CAMBIO: antes era 0.01 (~1.4s de constante de tiempo) - promediaba tanto que una tensión leve
// y breve del músculo (tono/rigidez, sin llegar a una contracción completa) quedaba diluida entre
// el resto de los 10s de reposo real y casi no se notaba en el valor final. Con 0.05 (~280ms de
// constante de tiempo) el valor reacciona mucho más rápido a cambios reales de tono. OJO: como
// "yyn" se reporta como el último valor del filtro al terminar la medición, ahora refleja más el
// tono RECIENTE (último ~1s) que un promedio de toda la ventana - si el paciente tensó a mitad de
// la medición pero se relajó del todo antes de que termine, ese pico de tono no queda capturado.
