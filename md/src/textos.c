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
    },
    [IDIOMA_EN] = {
        [TX_JUGAR] = "start", [TX_OPCIONES] = "options", [TX_VER_INTRO] = "watch intro",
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
    },
};

const char *textoIdioma(u8 id, u8 idioma)
{
    if (idioma >= IDIOMA_NUM) idioma = IDIOMA_ES;
    return id < TX_NUM ? TEXTOS[idioma][id] : "";
}

const char *texto(u8 id) { return textoIdioma(id, opt.idioma); }
