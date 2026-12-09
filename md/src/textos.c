#include "textos.h"
#include "fuente_data.h"
#include "textos_data.h"

u16 textoTile(char c)
{
    for (u16 i = 0; i < FUENTE_TILE_COUNT; i++)
        if (fuente_char[i] == c) return i;
    if (c >= 'B' && c <= 'Z') return textoTile((char)(c + 32));     /* mayúscula sin dibujo propio: la normal */
    return TEXTO_NO_HAY;
}

/* Los nombres de los idiomas van en su propio idioma. Las cadenas nuevas son cortas: Jaime puede retocarlas. */
static const char *const TEXTOS[IDIOMA_NUM][TX_NUM] = {
    [IDIOMA_ES] = {
        [TX_JUGAR] = "jugar", [TX_OPCIONES] = "opciones", [TX_VER_INTRO] = "ver intro",
        [TX_VER_FINAL] = "ver final",
        [TX_PRESENTA] = "presenta", [TX_UN_JUEGO_DE] = "un juego de",
        [TX_IDIOMA] = "idioma", [TX_ESPANOL] = "espa~ol", [TX_INGLES] = "english",
        [TX_MUSICA] = "m}sica", [TX_EFECTOS] = "efectos", [TX_BOTONES] = "botones",
        [TX_A_CORTO] = "a corto b largo", [TX_A_LARGO] = "a largo b corto",
        [TX_CRUCETA] = "cruceta salta", [TX_SI] = "si", [TX_NO] = "no",
        [TX_COLORES] = "colores", [TX_CPC] = "cpc", [TX_SUAVES] = "suaves",
        [TX_MODO_MD] = "modo md", [TX_VOLVER] = "volver",
        [TX_TEMPLO] = "templo", [TX_SELVA] = "selva", [TX_HIELO] = "hielo", [TX_FUEGO] = "fuego",
        [TX_CREDITOS] = tx_creditos_es, [TX_ELIGE_ZONA] = tx_elige_zona_es,
        [TX_CONTINUAR] = "continuar", [TX_SALIR_MENU] = "salir al men}", [TX_SEGURO] = "seguro?",
        [TX_INTRO_FECHA] = tx_intro_fecha_es, [TX_INTRO_TEMPLO] = tx_intro_templo_es,
        [TX_INTRO_TELEGRAMA1] = tx_intro_telegrama1_es, [TX_INTRO_TELEGRAMA2] = tx_intro_telegrama2_es,
        [TX_END1] = tx_end1_es, [TX_END2] = tx_end2_es, [TX_END21] = tx_end21_es,
        [TX_END5] = tx_end5_es, [TX_END6] = tx_end6_es, [TX_END7] = tx_end7_es, [TX_END8] = tx_end8_es,
        [TX_OUTTRO] = tx_outtro_es, [TX_OUTTRO2] = tx_outtro2_es,
    },
    [IDIOMA_EN] = {
        [TX_JUGAR] = "start", [TX_OPCIONES] = "options", [TX_VER_INTRO] = "watch intro",
        [TX_VER_FINAL] = "watch ending",
        [TX_PRESENTA] = "presents", [TX_UN_JUEGO_DE] = "a game by",
        [TX_IDIOMA] = "language", [TX_ESPANOL] = "espa~ol", [TX_INGLES] = "english",
        [TX_MUSICA] = "music", [TX_EFECTOS] = "effects", [TX_BOTONES] = "buttons",
        [TX_A_CORTO] = "a short b long", [TX_A_LARGO] = "a long b short",
        [TX_CRUCETA] = "d-pad jumps", [TX_SI] = "yes", [TX_NO] = "no",
        [TX_COLORES] = "colours", [TX_CPC] = "cpc", [TX_SUAVES] = "soft",
        [TX_MODO_MD] = "md mode", [TX_VOLVER] = "back",
        [TX_TEMPLO] = "temple", [TX_SELVA] = "jungle", [TX_HIELO] = "ice", [TX_FUEGO] = "fire",
        [TX_CREDITOS] = tx_creditos_en, [TX_ELIGE_ZONA] = tx_elige_zona_en,
        [TX_CONTINUAR] = "continue", [TX_SALIR_MENU] = "quit to menu", [TX_SEGURO] = "are you sure?",
        [TX_INTRO_FECHA] = tx_intro_fecha_en, [TX_INTRO_TEMPLO] = tx_intro_templo_en,
        [TX_INTRO_TELEGRAMA1] = tx_intro_telegrama1_en, [TX_INTRO_TELEGRAMA2] = tx_intro_telegrama2_en,
        [TX_END1] = tx_end1_en, [TX_END2] = tx_end2_en, [TX_END21] = tx_end21_en,
        [TX_END5] = tx_end5_en, [TX_END6] = tx_end6_en, [TX_END7] = tx_end7_en, [TX_END8] = tx_end8_en,
        [TX_OUTTRO] = tx_outtro_en, [TX_OUTTRO2] = tx_outtro2_en,
    },
};

const char *textoIdioma(u8 id, u8 idioma)
{
    if (idioma >= IDIOMA_NUM) idioma = IDIOMA_ES;
    return id < TX_NUM ? TEXTOS[idioma][id] : "";
}

const char *texto(u8 id) { return textoIdioma(id, opt.idioma); }

const char *textoCredito(u8 n, u8 linea)
{
    if (n >= 7 || linea >= 3) return "";
    return (opt.idioma == IDIOMA_EN ? tx_intro_creditos_en : tx_intro_creditos_es)[n][linea];
}

void textoDesplaza(char *buf, u8 ancho, const char *t, u16 pos)
{
    u16 n = 0;
    while (n < pos && t[n]) n++;            /* sin strlen: se compila igual con SGDK y en PC */
    for (u8 i = 0; i + 1 < ancho; i++) buf[i] = buf[i + 1];
    buf[ancho - 1] = n == pos && t[n] ? t[n] : ' ';
}
