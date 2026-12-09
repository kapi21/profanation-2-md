// Pruebas en PC de textos.c: toda cadena se puede escribir con la tipografía del juego, códigos del original y anchos.
// Necesita md/src/fuente_data.c (tools/export_md_marcador.py) y textos_data.c (tools/export_md_textos.py).
#include <stdio.h>
#include <string.h>
#include "textos.h"
#include "fuente_data.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { printf("FALLO linea %d: %s\n", __LINE__, #c); fails++; } } while (0)

static void test_todos_los_caracteres(void)
{
    for (u8 idioma = 0; idioma < IDIOMA_NUM; idioma++)
        for (u8 id = 0; id < TX_NUM; id++)
        {
            const char *s = textoIdioma(id, idioma);
            CHECK(s != NULL && s[0] != 0);
            for (const char *p = s; p && *p; p++)
                if (textoTile(*p) == TEXTO_NO_HAY)
                {
                    printf("  texto %d (idioma %d): sin glifo para '%c'\n", id, idioma, *p);
                    CHECK(0);
                }
        }
}

static void test_codigos(void)
{
    CHECK(FUENTE_TILE_COUNT == 51);
    CHECK(fuente_codigo[textoTile('a')] == 'A');         /* letra normal: código ASCII de la mayúscula */
    CHECK(fuente_codigo[textoTile('z')] == 'Z');
    CHECK(fuente_codigo[textoTile('A')] == 102 + 14);    /* T_MA */
    CHECK(fuente_codigo[textoTile('S')] == 106 + 14);    /* T_MS */
    CHECK(fuente_codigo[textoTile('B')] == 'B');         /* sin mayúscula de dibujo: la normal */
    CHECK(fuente_codigo[textoTile('~')] == 77 + 14);     /* T_ENIE */
    CHECK(fuente_codigo[textoTile('{')] == 99 + 14);     /* T_A */
    CHECK(fuente_codigo[textoTile('0')] == 86 + 14);
    CHECK(fuente_codigo[textoTile('9')] == 95 + 14);
    CHECK(fuente_codigo[textoTile(' ')] - 14 == 147);    /* espacio: tile 147 */
    CHECK(textoTile('@') == TEXTO_NO_HAY);
    CHECK(textoTile(0) == TEXTO_NO_HAY);
}

static void test_ancho(void)                /* etiqueta + espacio + valor más largo <= 28 */
{
    static const u8 FILAS[][3] = {
        {TX_IDIOMA, TX_ESPANOL, TX_INGLES}, {TX_BOTONES, TX_A_CORTO, TX_A_LARGO}, {TX_CRUCETA, TX_SI, TX_NO},
        {TX_COLORES, TX_CPC, TX_SUAVES}, {TX_MODO_MD, TX_SI, TX_NO}, {TX_MUSICA, TX_SI, TX_SI}, {TX_EFECTOS, TX_SI, TX_SI},
    };
    for (u8 idioma = 0; idioma < IDIOMA_NUM; idioma++)
        for (u8 f = 0; f < sizeof(FILAS) / sizeof(FILAS[0]); f++)
        {
            size_t a = strlen(textoIdioma(FILAS[f][1], idioma)), b = strlen(textoIdioma(FILAS[f][2], idioma));
            CHECK(strlen(textoIdioma(FILAS[f][0], idioma)) + 1 + (a > b ? a : b) <= 28);
        }
}

static void test_idioma(void)
{
    opDefecto(&opt);
    CHECK(strcmp(texto(TX_JUGAR), "jugar") == 0);
    opt.idioma = IDIOMA_EN;
    CHECK(strcmp(texto(TX_JUGAR), "start") == 0);
    opt.idioma = 9;                         /* fuera de rango: español */
    CHECK(strcmp(texto(TX_JUGAR), "jugar") == 0);
    CHECK(strncmp(textoIdioma(TX_CREDITOS, IDIOMA_EN), "year 2017", 9) == 0);
}

static void test_credito_port(void)         /* tras el texto del original, el crédito de la versión de MD */
{
    static const char FIN[] = "Abu Simbel - md version by kapitostes 2026";
    for (u8 idioma = 0; idioma < IDIOMA_NUM; idioma++)
    {
        const char *s = textoIdioma(TX_CREDITOS, idioma);
        CHECK(strlen(s) > strlen(FIN) && strcmp(s + strlen(s) - strlen(FIN), FIN) == 0);
    }
}

static void test_intro(void)
{
    opDefecto(&opt);
    CHECK(strcmp(texto(TX_INTRO_FECHA), "1985") == 0);
    CHECK(strcmp(texto(TX_INTRO_TEMPLO), "templo de Ramses ii") == 0);
    CHECK(strncmp(texto(TX_INTRO_TELEGRAMA1), "enhorabuena. stop. ", 19) == 0);
    CHECK(strcmp(textoCredito(0, 0), "4mhz.es-lordfred") == 0);
    CHECK(strcmp(textoCredito(0, 1), "") == 0);
    CHECK(strcmp(textoCredito(0, 2), "   presentan") == 0);
    CHECK(strcmp(textoCredito(1, 0), "Profanation 2") == 0);
    CHECK(strcmp(textoCredito(6, 2), "Alfonso Azpiri") == 0);
    CHECK(strcmp(textoCredito(7, 0), "") == 0);
    for (u8 idioma = 0; idioma < IDIOMA_NUM; idioma++)
    {
        opt.idioma = idioma;
        for (u8 n = 0; n < 7; n++)
            for (u8 l = 0; l < 3; l++)
            {
                const char *s = textoCredito(n, l);
                CHECK(strlen(s) <= 17);      /* cabe desde la columna 15 */
                for (; *s; s++) CHECK(textoTile(*s) != TEXTO_NO_HAY);
            }
    }
    CHECK(strcmp(texto(TX_INTRO_TEMPLO), "temple of Ramses ii") == 0);
    char buf[4] = "   ";
    textoDesplaza(buf, 3, "ab", 0); CHECK(strcmp(buf, "  a") == 0);
    textoDesplaza(buf, 3, "ab", 1); CHECK(strcmp(buf, " ab") == 0);
    textoDesplaza(buf, 3, "ab", 2); CHECK(strcmp(buf, "ab ") == 0);
}

static void test_final(void)
{
    opDefecto(&opt);
    CHECK(strncmp(texto(TX_END1), "enhorabuena .stop. del templo de Abu Simbel", 43) == 0);
    CHECK(strcmp(texto(TX_END2), "por fin mi sue~o hecho realidad!") == 0);
    CHECK(strstr(texto(TX_END21), "no quiero despertar!") != NULL);
    CHECK(strncmp(texto(TX_END5), "uy perd|n .stop.", 16) == 0);
    CHECK(strcmp(texto(TX_END6), "bueno, va...no est{ mal...") == 0);
    CHECK(strstr(texto(TX_END7), "camelot?") != NULL);
    CHECK(strstr(texto(TX_END8), "game over") != NULL);
    CHECK(strcmp(texto(TX_OUTTRO), "ja ja ja... has sucumbido al poder de Abu Simbel. eres muy malo .stop.") == 0);
    CHECK(strcmp(texto(TX_OUTTRO2), "game over") == 0);
    opt.idioma = IDIOMA_EN;
    CHECK(strncmp(texto(TX_END1), "congratulations .stop. from the Abu Simbel", 42) == 0);
    CHECK(strcmp(texto(TX_OUTTRO), "ha ha ha... you felt under the power of Abu Simbel. you suck .stop.") == 0);
    CHECK(strcmp(texto(TX_OUTTRO2), "game over") == 0);
    CHECK(strstr(texto(TX_END7), "camelot?") != NULL);   /* typo del original: wich */
}

int main(void)
{
    test_todos_los_caracteres();
    test_codigos();
    test_ancho();
    test_idioma();
    test_credito_port();
    test_intro();
    test_final();
    if (fails) { printf("test_textos: %d fallos de %d\n", fails, total); return 1; }
    printf("test_textos: %d de %d pruebas bien\n", total, total);
    return 0;
}
