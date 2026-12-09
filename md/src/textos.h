// Textos del port en español e inglés con la tipografía del juego (fuente_data.c, tools/export_md_marcador.py). Sin SGDK:
// se compila igual en la ROM y en PC (md/tests/test_textos.c).
//
// Codificación de las cadenas (ASCII): a-z = letra normal del original; A E P R S = mayúscula de dibujo (T_MA..T_MS);
// otras mayúsculas = letra normal; 0-9; . , - ? ; ! = ¡; { | } = á ó ú; ~ = ñ; espacio. La tipografía no tiene é ni í.
#pragma once
#include "opciones.h"

enum
{
    TX_JUGAR, TX_OPCIONES, TX_VER_INTRO, TX_VER_FINAL, TX_PRESENTA, TX_UN_JUEGO_DE,
    TX_IDIOMA, TX_ESPANOL, TX_INGLES, TX_MUSICA, TX_EFECTOS, TX_BOTONES, TX_A_CORTO, TX_A_LARGO,
    TX_CRUCETA, TX_SI, TX_NO, TX_COLORES, TX_CPC, TX_SUAVES, TX_MODO_MD, TX_VOLVER,
    TX_TEMPLO, TX_SELVA, TX_HIELO, TX_FUEGO, TX_CREDITOS, TX_ELIGE_ZONA,
    TX_CONTINUAR, TX_SALIR_MENU, TX_SEGURO,
    TX_INTRO_FECHA, TX_INTRO_TEMPLO, TX_INTRO_TELEGRAMA1, TX_INTRO_TELEGRAMA2,
    TX_END1, TX_END2, TX_END21, TX_END5, TX_END6, TX_END7, TX_END8,
    TX_OUTTRO, TX_OUTTRO2,
    TX_NUM
};

#define TEXTO_NO_HAY    0xFFFF

u16 textoTile(char c);              // índice en fuente_tiles; TEXTO_NO_HAY si la tipografía no lo tiene
const char *texto(u8 id);           // en el idioma de opt.idioma
const char *textoIdioma(u8 id, u8 idioma);
const char *textoCredito(u8 n, u8 linea);   // créditos de la intro (n 0-6, línea 0-2); fuera de rango ""
// Scroll_Texto: corre buf una letra a la izquierda y mete la letra pos de t (o un espacio si se ha acabado)
void textoDesplaza(char *buf, u8 ancho, const char *t, u16 pos);
