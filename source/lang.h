// Idiomas de la interfaz / UI languages.
// Todo el texto del codigo esta en espanol; TR("texto") devuelve su version en ingles cuando g_lang == 1.
// All text in the code is Spanish; TR("text") returns its English version when g_lang == 1.
// Las traducciones estan en lang.c / Translations live in lang.c.
#pragma once
enum { LANG_ES = 0, LANG_EN = 1 };
extern int g_lang;                 // idioma actual / current language
void lang_init(void);              // llamar una vez al inicio, antes de crear hilos / call once at start, before threads
const char *TR(const char *es);    // traduce un texto fijo; si no hay traduccion devuelve el mismo / returns the same text if untranslated
const char *TR_EN(const char *es);   // siempre en ingles, sin importar el idioma (para lo que se escribe en la SD) / always English (for what is written to the SD)
