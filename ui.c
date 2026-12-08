/*
 * ui.c — minimalisme volontaire : aucune dependance externe (pas de ncurses).
 * Compatible Linux (termios, ioctl) et Windows (Win32 Console API, MinGW).
 *
 * Le canevas est une grille de cellules (codepoint Unicode + attribut).
 * Le rendu se fait en une seule ecriture avec des sequences ANSI, ce qui
 * evite les scintillements et permet de dessiner des cadres UTF-8 propres.
 */

#include <ctype.h>
#include <locale.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <conio.h>
  #include <io.h>
  #include <direct.h>
  #define MKDIR_PORTABLE(p) _mkdir(p)
#else
  #include <sys/ioctl.h>
  #include <sys/select.h>
  #include <sys/stat.h>
  #include <sys/time.h>
  #include <sys/types.h>
  #include <termios.h>
  #include <unistd.h>
  #define MKDIR_PORTABLE(p) mkdir((p), 0700)
#endif

#include "ui.h"
#include "themes.h"

typedef struct {
    unsigned cp;            /* 0 = espace */
    UiAttr attr;
} Cellule;

/* Style applique aux cellules non dessinees (fond) et aux titres de boites. */
static UiAttr attr_defaut;
static UiAttr attr_titre;

static Cellule *grille;
static int largeur;
static int hauteur;

static char *sortie;
static size_t sortie_len;
static size_t sortie_cap;

#ifdef _WIN32
static HANDLE h_stdin = INVALID_HANDLE_VALUE;
static HANDLE h_stdout = INVALID_HANDLE_VALUE;
static DWORD mode_stdin_orig = 0;
static DWORD mode_stdout_orig = 0;
static UINT cp_orig = 0;
static UINT cp_out_orig = 0;
static bool win_mode_actif = false;
static bool stdin_est_console = false;
#else
static struct termios terme_initial;
static bool terme_actif = false;
#endif

static bool ferme = false;

static void redimensionner(void);

/* ---------- buffer de sortie ---------- */

static void reserver(size_t besoin) {
    size_t nv;
    char *p;

    if (sortie_cap >= besoin + 1) return;
    nv = sortie_cap ? sortie_cap : 4096;
    while (nv < besoin + 1) nv *= 2;
    p = realloc(sortie, nv);
    if (p == NULL) return;          /* on ignore proprement les erreurs */
    sortie = p;
    sortie_cap = nv;
}

static void ajouter(const char *s, size_t n) {
    if (n > (size_t)-1 - sortie_len - 1) return;
    reserver(sortie_len + n);
    if (sortie_len + n >= sortie_cap) return;
    memcpy(sortie + sortie_len, s, n);
    sortie_len += n;
    sortie[sortie_len] = '\0';
}

static void ajouter_chaine(const char *s) {
    ajouter(s, strlen(s));
}

static void ajouter_formate(const char *fmt, ...) {
    char tmp[512];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    ajouter_chaine(tmp);
}

/* ---------- attributs (couleurs vraies, replis 256 / 8 couleurs) ---------- */

UiAttr ui_attr(int fg, int bg, unsigned drapeaux) {
    UiAttr a = (UiAttr)(drapeaux & 0xFu);

    if (fg >= 0) a |= (1ull << 4) | ((UiAttr)(fg & 0xFFFFFF) << 5);
    if (bg >= 0) a |= (1ull << 29) | ((UiAttr)(bg & 0xFFFFFF) << 30);
    return a;
}

void ui_attribut_defaut(UiAttr a) { attr_defaut = a; }
void ui_attribut_titre(UiAttr a)  { attr_titre = a; }

/* Capacite couleur du terminal : 3 = 24 bits, 2 = 256 couleurs, 1 = 8. */
static int capacite_couleur(void) {
    static int cap = -1;
    const char *ct, *term;

    if (cap >= 0) return cap;
    cap = 1;
    ct = getenv("COLORTERM");
    term = getenv("TERM");
    if ((ct && (strstr(ct, "truecolor") || strstr(ct, "24bit"))) ||
        (term && (strstr(term, "24bit") || strstr(term, "truecolor") ||
                  strstr(term, "kitty") || strstr(term, "wezterm") ||
                  strstr(term, "ghostty") || strstr(term, "alacritty"))))
        cap = 3;
    else if (term && strstr(term, "256color"))
        cap = 2;
#ifdef _WIN32
    /* Windows 10 build 1709+ et Windows Terminal supportent truecolor */
    if (cap == 1 && win_mode_actif)
        cap = 3;
#endif
    return cap;
}

/* Projette une couleur 24 bits sur le cube 256 (38;5;n / 48;5;n). */
static int vers_256(unsigned rgb) {
    static const int niveaux[6] = {0, 95, 135, 175, 215, 255};
    int r = (int)((rgb >> 16) & 0xFF), g = (int)((rgb >> 8) & 0xFF);
    int b = (int)(rgb & 0xFF);
    int ir = 0, ig = 0, ib = 0, i, meilleur = 1 << 30, courant;

    /* recherche exhaustive du plus proche (216 combinaisons) */
    for (i = 0; i < 216; i++) {
        int rr = niveaux[(i / 36) % 6], gg = niveaux[(i / 6) % 6];
        int bb = niveaux[i % 6];
        int dr = rr - r, dg = gg - g, db = bb - b;

        courant = dr * dr + dg * dg + db * db;
        if (courant < meilleur) { meilleur = courant; ir = i / 36; ig = (i / 6) % 6; ib = i % 6; }
    }
    return 16 + 36 * ir + 6 * ig + ib;
}

/* Projette une couleur 24 bits sur les 8 couleurs ANSI de base. */
static int vers_8(unsigned rgb) {
    static const unsigned palette[8] = {
        0x000000, 0xCD0000, 0x00CD00, 0xCDCD00,
        0x0000EE, 0xCD00CD, 0x00CDCD, 0xE5E5E5
    };
    int r = (int)((rgb >> 16) & 0xFF), g = (int)((rgb >> 8) & 0xFF);
    int b = (int)(rgb & 0xFF);
    int i, meilleur = 1 << 30, idx = 7;

    for (i = 0; i < 8; i++) {
        int dr = (int)((palette[i] >> 16) & 0xFF) - r;
        int dg = (int)((palette[i] >> 8) & 0xFF) - g;
        int db = (int)(palette[i] & 0xFF) - b;
        int d = dr * dr + dg * dg + db * db;

        if (d < meilleur) { meilleur = d; idx = i; }
    }
    return idx;
}

static void ajouter_couleur(UiAttr attr, int fond) {
    uint64_t bits = fond ? (attr >> 30) & 0xFFFFFFull : (attr >> 5) & 0xFFFFFFull;
    unsigned rgb = (unsigned)bits;

    switch (capacite_couleur()) {
    case 3:
        ajouter_formate("%d;2;%u;%u;%u", fond ? 48 : 38,
                        rgb >> 16, (rgb >> 8) & 0xFF, rgb & 0xFF);
        break;
    case 2:
        ajouter_formate("%d;5;%d", fond ? 48 : 38, vers_256(rgb));
        break;
    default:
        ajouter_formate("%d", (fond ? 40 : 30) + vers_8(rgb));
        break;
    }
}

static void ajouter_sgr(UiAttr attr) {
    ajouter_chaine("\033[0");
    if (attr & UI_GRAS)     ajouter_chaine(";1");
    if (attr & UI_FAIBLE)   ajouter_chaine(";2");
    if (attr & UI_SOULIGNE) ajouter_chaine(";4");
    if (attr & UI_INVERSE)  ajouter_chaine(";7");
    if (attr & (1ull << 4))  { ajouter_chaine(";"); ajouter_couleur(attr, 0); }
    if (attr & (1ull << 29)) { ajouter_chaine(";"); ajouter_couleur(attr, 1); }
    ajouter_chaine("m");
}

/* ---------- UTF-8 ---------- */

static unsigned utf8_lire(const char **p) {
    const unsigned char *s = (const unsigned char *)*p;
    unsigned c = s[0];

    if (c < 0x80) { *p += 1; return c; }
    if ((c & 0xE0) == 0xC0 && s[1]) {
        *p += 2;
        return ((c & 0x1Fu) << 6) | (s[1] & 0x3Fu);
    }
    if ((c & 0xF0) == 0xE0 && s[1] && s[2]) {
        *p += 3;
        return ((c & 0x0Fu) << 12) | ((s[1] & 0x3Fu) << 6) | (s[2] & 0x3Fu);
    }
    if ((c & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) {
        *p += 4;
        return ((c & 0x07u) << 18) | ((s[1] & 0x3Fu) << 12) |
               ((s[2] & 0x3Fu) << 6) | (s[3] & 0x3Fu);
    }
    *p += 1;
    return c;
}

static void utf8_ecrire(char **p, unsigned cp) {
    char *d = *p;

    if (cp < 0x80) {
        *d++ = (char)cp;
    } else if (cp < 0x800) {
        *d++ = (char)(0xC0 | (cp >> 6));
        *d++ = (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        *d++ = (char)(0xE0 | (cp >> 12));
        *d++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *d++ = (char)(0x80 | (cp & 0x3F));
    } else {
        *d++ = (char)(0xF0 | (cp >> 18));
        *d++ = (char)(0x80 | ((cp >> 12) & 0x3F));
        *d++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *d++ = (char)(0x80 | (cp & 0x3F));
    }
    *p = d;
}

/* ---------- cycle de vie ---------- */

void ui_init(void) {
    setlocale(LC_ALL, "");

#ifdef _WIN32
    h_stdin = GetStdHandle(STD_INPUT_HANDLE);
    h_stdout = GetStdHandle(STD_OUTPUT_HANDLE);
    cp_orig = GetConsoleCP();
    cp_out_orig = GetConsoleOutputCP();
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    if (h_stdin != INVALID_HANDLE_VALUE && h_stdout != INVALID_HANDLE_VALUE) {
        if (GetConsoleMode(h_stdin, &mode_stdin_orig)) {
            stdin_est_console = true;
            DWORD in_mode = (mode_stdin_orig & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
            in_mode |= 0x0200; /* ENABLE_VIRTUAL_TERMINAL_INPUT */
            SetConsoleMode(h_stdin, in_mode);
        }
        if (GetConsoleMode(h_stdout, &mode_stdout_orig)) {
            DWORD out_mode = mode_stdout_orig | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
                                              | 0x0008 /* DISABLE_NEWLINE_AUTO_RETURN */;
            SetConsoleMode(h_stdout, out_mode);
            win_mode_actif = true;
        }
    }
#else
    struct termios t;
    if (tcgetattr(STDIN_FILENO, &terme_initial) == 0) {
        t = terme_initial;
        t.c_lflag &= ~(ICANON | ECHO | ISIG);
        t.c_iflag &= ~(IXON | ICRNL | INLCR | IGNCR);
        t.c_cc[VMIN] = 1;
        t.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &t) == 0)
            terme_actif = true;
    }
#endif

    atexit(ui_close);
    printf("\033[?1049h\033[?25l\033[2J\033]0;Projet-Algo - TUI\007");
    fflush(stdout);
    redimensionner();
}

void ui_close(void) {
    if (ferme) return;
    ferme = true;
    printf("\033[0m\033[?25h\033[?1049l");
    fflush(stdout);

#ifdef _WIN32
    if (win_mode_actif) {
        if (h_stdin != INVALID_HANDLE_VALUE)
            SetConsoleMode(h_stdin, mode_stdin_orig);
        if (h_stdout != INVALID_HANDLE_VALUE)
            SetConsoleMode(h_stdout, mode_stdout_orig);
        win_mode_actif = false;
    }
    if (cp_orig) SetConsoleCP(cp_orig);
    if (cp_out_orig) SetConsoleOutputCP(cp_out_orig);
#else
    if (terme_actif) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &terme_initial);
        terme_actif = false;
    }
#endif
}

int ui_largeur(void) { return largeur; }
int ui_hauteur(void) { return hauteur; }

static void redimensionner(void) {
    int w = 80, h = 24;

#ifdef _WIN32
    if (h_stdout != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(h_stdout, &csbi)) {
            w = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            h = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
        }
    }
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        w = ws.ws_col;
        h = ws.ws_row;
    }
#endif
    if (w < 20) w = 80;
    if (h < 10) h = 24;
    if (w == largeur && h == hauteur) return;
    free(grille);
    grille = calloc((size_t)w * (size_t)h, sizeof *grille);
    if (grille == NULL) {
        largeur = 0;
        hauteur = 0;
        return;
    }
    largeur = w;
    hauteur = h;
}

void ui_begin(void) {
    size_t n, i;

    redimensionner();
    if (grille == NULL) return;
    n = (size_t)largeur * (size_t)hauteur;
    for (i = 0; i < n; i++) {
        grille[i].cp = 0;
        grille[i].attr = attr_defaut;   /* fond du theme courant */
    }
}

void ui_end(void) {
    int x, y;
    UiAttr courant = ~(UiAttr)0;

    if (grille == NULL) return;
    sortie_len = 0;

    for (y = 0; y < hauteur; y++) {
        ajouter_formate("\033[%d;1H\033[K", y + 1);
        for (x = 0; x < largeur; x++) {
            Cellule *c = &grille[(size_t)y * largeur + x];
            char tmp[5];
            char *p = tmp;

            if (c->attr != courant) {
                ajouter_sgr(c->attr);
                courant = c->attr;
            }
            /* Un caractere de controle ne doit jamais deplacer le curseur. */
            utf8_ecrire(&p, (c->cp && c->cp >= 32) ? c->cp : ' ');
            ajouter(tmp, (size_t)(p - tmp));
        }
    }
    ajouter_chaine("\033[0m");
    if (sortie_len) fwrite(sortie, 1, sortie_len, stdout);
    fflush(stdout);
}

/* ---------- primitives ---------- */

static void poser(int x, int y, unsigned cp, UiAttr attr) {
    if (grille == NULL || x < 0 || y < 0 || x >= largeur || y >= hauteur) return;
    grille[(size_t)y * largeur + x].cp = cp;
    grille[(size_t)y * largeur + x].attr = attr;
}

void ui_fill(int x, int y, int w, int h, UiAttr attr, unsigned cp) {
    int i, j;

    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            poser(i, j, cp, attr);
}

void ui_text(int x, int y, UiAttr attr, const char *s) {
    const char *p = s;
    int col = x;

    if (p == NULL) return;
    while (*p && col < largeur) {
        unsigned cp = utf8_lire(&p);
        poser(col++, y, cp, attr);
    }
}

void ui_textn(int x, int y, int w, UiAttr attr, const char *s) {
    const char *p = s;
    int col = x;

    if (p == NULL || w <= 0) return;
    while (*p && *p != '\n' && col < largeur && col < x + w) {
        unsigned cp = utf8_lire(&p);
        poser(col++, y, cp, attr);
    }
}

void ui_textf(int x, int y, UiAttr attr, const char *fmt, ...) {
    char tmp[1024];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    ui_text(x, y, attr, tmp);
}

void ui_box(int x, int y, int w, int h, UiAttr attr, const char *titre) {
    int i;

    if (w < 2 || h < 2) return;
    ui_fill(x, y, w, h, attr, 0);
    poser(x, y, 0x250C, attr);             /* ┌ */
    poser(x + w - 1, y, 0x2510, attr);     /* ┐ */
    poser(x, y + h - 1, 0x2514, attr);     /* └ */
    poser(x + w - 1, y + h - 1, 0x2518, attr); /* ┘ */
    for (i = x + 1; i < x + w - 1; i++) {
        poser(i, y, 0x2500, attr);         /* ─ */
        poser(i, y + h - 1, 0x2500, attr);
    }
    for (i = y + 1; i < y + h - 1; i++) {
        poser(x, i, 0x2502, attr);         /* │ */
        poser(x + w - 1, i, 0x2502, attr);
    }
    if (titre && *titre && w > 4) {
        char tmp[160];
        snprintf(tmp, sizeof tmp, " %s ", titre);
        ui_text(x + 2, y, attr_titre, tmp);
    }
}

/* ---------- clavier ---------- */

static bool octet_disponible(int ms) {
#ifdef _WIN32
    DWORD debut = GetTickCount();
    do {
        if (stdin_est_console) {
            if (_kbhit()) return true;
        } else {
            DWORD dispo = 0;
            if (PeekNamedPipe(h_stdin, NULL, 0, NULL, &dispo, NULL) && dispo > 0)
                return true;
        }
        Sleep(2);
    } while (GetTickCount() - debut < (DWORD)ms);
    return false;
#else
    fd_set fds;
    struct timeval tv;

    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    tv.tv_sec = 0;
    tv.tv_usec = ms * 1000;
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
#endif
}

static Touche touche(TypeTouche type, int code) {
    Touche t;
    t.type = type;
    t.code = code;
    return t;
}

static int lire_octet(void) {
#ifdef _WIN32
    if (stdin_est_console) {
        return _getch();
    } else {
        unsigned char c;
        DWORD lus = 0;
        if (ReadFile(h_stdin, &c, 1, &lus, NULL) && lus == 1)
            return (int)c;
        return EOF;
    }
#else
    unsigned char c;

    if (read(STDIN_FILENO, &c, 1) == 1) return (int)c;
    return EOF;
#endif
}

Touche ui_key(void) {
    int c;

    c = lire_octet();
    if (c == EOF) return touche(TOUCHE_ECHAP, 0);

#ifdef _WIN32
    /* Touches de fonction et fleches via la console Windows (_getch) */
    if (c == 0 || (unsigned char)c == 0xE0) {
        int d = lire_octet();
        switch (d) {
        case 72: return touche(TOUCHE_HAUT, 0);
        case 80: return touche(TOUCHE_BAS, 0);
        case 75: return touche(TOUCHE_GAUCHE, 0);
        case 77: return touche(TOUCHE_DROITE, 0);
        case 71: return touche(TOUCHE_DEBUT, 0);
        case 79: return touche(TOUCHE_FIN, 0);
        case 73: return touche(TOUCHE_PAGE_HAUT, 0);
        case 81: return touche(TOUCHE_PAGE_BAS, 0);
        case 83: return touche(TOUCHE_SUPPR, 0);
        default: return touche(TOUCHE_AUCUNE, 0);
        }
    }
#endif

    if (c == 27) {
        int d, e;

        if (!octet_disponible(60)) return touche(TOUCHE_ECHAP, 0);
        d = lire_octet();
        if (d == '[' || d == 'O') {
            if (!octet_disponible(60)) return touche(TOUCHE_ECHAP, 0);
            e = lire_octet();
            switch (e) {
            case 'A': return touche(TOUCHE_HAUT, 0);
            case 'B': return touche(TOUCHE_BAS, 0);
            case 'C': return touche(TOUCHE_DROITE, 0);
            case 'D': return touche(TOUCHE_GAUCHE, 0);
            case 'H': return touche(TOUCHE_DEBUT, 0);
            case 'F': return touche(TOUCHE_FIN, 0);
            case '1': case '7':
                if (octet_disponible(60) && lire_octet() == '~')
                    return touche(TOUCHE_DEBUT, 0);
                return touche(TOUCHE_ECHAP, 0);
            case '4':
                if (octet_disponible(60) && lire_octet() == '~')
                    return touche(TOUCHE_FIN, 0);
                return touche(TOUCHE_ECHAP, 0);
            case '3':
                if (octet_disponible(60) && lire_octet() == '~')
                    return touche(TOUCHE_SUPPR, 0);
                return touche(TOUCHE_ECHAP, 0);
            case '5': return touche(TOUCHE_PAGE_HAUT, 0);
            case '6': return touche(TOUCHE_PAGE_BAS, 0);
            default:  return touche(TOUCHE_ECHAP, 0);
            }
        }
        if (d >= 32 && d < 127) return touche(TOUCHE_CARACTERE, d);
        return touche(TOUCHE_ECHAP, 0);
    }

    switch (c) {
    case '\n': case '\r': return touche(TOUCHE_ENTREE, 0);
    case '\t':            return touche(TOUCHE_TAB, 0);
    case 127: case 8:     return touche(TOUCHE_RETOUR, 0);
    default: break;
    }

    if (c >= 0xC0) {
        unsigned cp = (unsigned)c;
        unsigned attendu = (cp < 0xE0) ? 1 : (cp < 0xF0 ? 2 : 3);
        unsigned i;

        for (i = 0; i < attendu; i++) {
            int s;
            if (!octet_disponible(60)) break;
            s = lire_octet();
            if ((s & 0xC0) != 0x80) break;
            cp = (cp << 6) | (unsigned)(s & 0x3F);
        }
        /* Reconstruit le codepoint a partir des bits de depart. */
        if (attendu == 1) cp = (((unsigned)c & 0x1Fu) << 6) | (cp & 0x3Fu);
        else if (attendu == 2) cp = (((unsigned)c & 0x0Fu) << 12) | (cp & 0xFFFu);
        else cp = (((unsigned)c & 0x07u) << 18) | (cp & 0xFFFFFu);
        return touche(TOUCHE_CARACTERE, (int)cp);
    }

    return touche(TOUCHE_CARACTERE, c);
}

/* ---------- champ de saisie ---------- */

void champ_init(Champ *c, const char *valeur, int max, bool numerique) {
    memset(c, 0, sizeof *c);
    if (max > (int)sizeof c->buf - 1) max = (int)sizeof c->buf - 1;
    c->max = max;
    c->numerique = numerique;
    if (valeur) {
        snprintf(c->buf, sizeof c->buf, "%s", valeur);
        c->len = (int)strlen(c->buf);
        c->pos = c->len;
    }
}

bool champ_key(Champ *c, Touche t) {
    switch (t.type) {
    case TOUCHE_ENTREE:
        return true;
    case TOUCHE_GAUCHE:
        if (c->pos > 0) c->pos--;
        break;
    case TOUCHE_DROITE:
        if (c->pos < c->len) c->pos++;
        break;
    case TOUCHE_DEBUT:
        c->pos = 0;
        break;
    case TOUCHE_FIN:
        c->pos = c->len;
        break;
    case TOUCHE_RETOUR:
        if (c->pos > 0) {
            memmove(c->buf + c->pos - 1, c->buf + c->pos,
                    (size_t)(c->len - c->pos) + 1);
            c->pos--;
            c->len--;
        }
        break;
    case TOUCHE_SUPPR:
        if (c->pos < c->len) {
            memmove(c->buf + c->pos, c->buf + c->pos + 1,
                    (size_t)(c->len - c->pos));
            c->len--;
        }
        break;
    case TOUCHE_CARACTERE: {
        char car;
        int code = t.code;

        if (code < 32 || code > 126) break;
        if (c->numerique && !isdigit((unsigned char)code) &&
            code != '.' && code != ',' && code != '-' && code != '+') break;
        if (c->len >= c->max) break;
        car = (char)code;
        memmove(c->buf + c->pos + 1, c->buf + c->pos,
                (size_t)(c->len - c->pos) + 1);
        c->buf[c->pos++] = car;
        c->len++;
        break;
    }
    default:
        break;
    }
    return false;
}

void champ_draw(int x, int y, int w, UiAttr inactif, UiAttr actif,
                UiAttr curseur, const Champ *c, bool focus) {
    int i, debut = 0;
    UiAttr fond = focus ? actif : inactif;

    if (w < 2) return;
    if (c->pos >= w - 1) debut = c->pos - (w - 2);
    ui_fill(x, y, w, 1, fond, ' ');
    for (i = 0; i < w - 1; i++) {
        int idx = debut + i;
        UiAttr a = (idx == c->pos && focus) ? curseur : fond;
        unsigned cp = (idx >= 0 && idx < c->len) ? (unsigned char)c->buf[idx] : ' ';
        poser(x + i, y, cp, a);
    }
}

bool champ_entier(const Champ *c, int min, int max, int *out) {
    char *fin;
    long v;

    if (c->len == 0) return false;
    v = strtol(c->buf, &fin, 10);
    if (*fin != '\0' || v < min || v > max) return false;
    *out = (int)v;
    return true;
}

bool champ_reel(const Champ *c, double min, double max, double *out) {
    char tmp[80];
    char *fin;
    double v;
    int i;

    if (c->len == 0) return false;
    memcpy(tmp, c->buf, (size_t)c->len + 1);
    for (i = 0; i < c->len; i++)
        if (tmp[i] == ',') tmp[i] = '.';       /* separateur francais */
    v = strtod(tmp, &fin);
    if (*fin != '\0' || v < min || v > max) return false;
    *out = v;
    return true;
}

/* =========================================================================
 * IMPLEMENTATION DES THEMES (integree pour permettre de compiler sans themes.c)
 * ========================================================================= */

#define D UI_COULEUR_DEFAUT

static const Theme THEMES[] = {
    {"Défaut", "defaut",
     "Schème d'origine, fond du terminal.",
     D, 0xE5E5E5, 0xE5E5E5, 0x00CDCD, 0x00CDCD, 0x000000,
     0xCD0000, 0x00CD00, 0xE5E500},

    {"Catppuccin Mocha", "catppuccin-mocha",
     "Pastel sombre et velouté, le plus populaire.",
     0x1E1E2E, 0xCDD6F4, 0xA6ADC8, 0xCBA6F7, 0xCBA6F7, 0x1E1E2E,
     0xF38BA8, 0xA6E3A1, 0xF9E2AF},

    {"Catppuccin Latte", "catppuccin-latte",
     "Version claire et douce de Catppuccin.",
     0xEFF1F5, 0x4C4F69, 0x6C6F85, 0x8839EF, 0x8839EF, 0xEFF1F5,
     0xD20F39, 0x40A02B, 0xDF8E1D},

    {"Tokyo Night", "tokyo-night",
     "Bleu nuit profond, accents néon doux.",
     0x1A1B26, 0xC0CAF5, 0x565F89, 0x7AA2F7, 0x7AA2F7, 0x1A1B26,
     0xF7768E, 0x9ECE6A, 0xE0AF68},

    {"Argonaut", "argonaut",
     "Sombre et marin, turquoise caractéristique.",
     0x0E141B, 0xD6DEEB, 0x63707E, 0x7FDBCA, 0x7FDBCA, 0x0E141B,
     0xF07178, 0xADDB67, 0xFFDB60},

    {"Dracula", "dracula",
     "Contraste fort, violet et rose électrique.",
     0x282A36, 0xF8F8F2, 0x6272A4, 0xBD93F9, 0xBD93F9, 0x282A36,
     0xFF5555, 0x50FA7B, 0xF1FA8C},

    {"Rosé Pine", "rose-pine",
     "Élégant et feutré, mauve poudré.",
     0x191724, 0xE0DEF4, 0x6E6A86, 0xC4A7E7, 0xC4A7E7, 0x191724,
     0xEB6F92, 0xEBBCBA, 0xF6C177},

    {"Gruvbox Dark", "gruvbox-dark",
     "Chaleureux et rétro, jaunes orangés.",
     0x282828, 0xEBDBB2, 0x928374, 0xFABD2F, 0xFABD2F, 0x282828,
     0xFB4934, 0xB8BB26, 0xFABD2F},

    {"Solarized Dark", "solarized-dark",
     "Le classique à faible contraste scientifiquement fondé.",
     0x002B36, 0x839496, 0x586E75, 0x268BD2, 0x268BD2, 0xFDF6E3,
     0xDC322F, 0x859900, 0xB58900},
};

#define NB_THEMES ((int)(sizeof THEMES / sizeof THEMES[0]))

static int theme_courant_idx = 0;

int themes_nombre(void) { return NB_THEMES; }

const Theme *themes_lire(int index) {
    if (index < 0 || index >= NB_THEMES) index = 0;
    return &THEMES[index];
}

const Theme *theme_courant(void) { return &THEMES[theme_courant_idx]; }
int theme_courant_index(void) { return theme_courant_idx; }

int theme_index_par_id(const char *identifiant) {
    int i;

    if (identifiant == NULL) return 0;
    for (i = 0; i < NB_THEMES; i++)
        if (strcmp(THEMES[i].identifiant, identifiant) == 0) return i;
    return 0;
}

void theme_appliquer(int index) {
    const Theme *t = themes_lire(index);

    theme_courant_idx = (index >= 0 && index < NB_THEMES) ? index : 0;
    /* Fond d'ecran et titres de fenetres suivent le theme. */
    ui_attribut_defaut(ui_attr(t->texte, t->fond, 0));
    ui_attribut_titre(ui_attr(t->jaune, t->fond, UI_GRAS));
}

UiAttr at_bord(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->accent, t->fond, 0);
}

UiAttr at_titre(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->accent, t->fond, UI_GRAS);
}

UiAttr at_texte(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->texte, t->fond, 0);
}

UiAttr at_dim(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->dim, t->fond, UI_FAIBLE);
}

UiAttr at_selection(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->selection_texte, t->selection_fond, UI_GRAS);
}

UiAttr at_ok(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->ok, t->fond, 0);
}

UiAttr at_erreur(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->erreur, t->fond, UI_GRAS);
}

UiAttr at_jaune(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->jaune, t->fond, UI_GRAS);
}

UiAttr at_bande_ok(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->selection_texte, t->ok, UI_GRAS);
}

UiAttr at_bande_erreur(void) {
    const Theme *t = theme_courant();
    return ui_attr(t->selection_texte, t->erreur, UI_GRAS);
}

UiAttr at_champ_actif(void)    { return at_selection(); }
UiAttr at_champ_inactif(void)  { return at_texte(); }
UiAttr at_champ_curseur(void)  { return at_selection(); }

static bool chemin_config(char *dst, size_t cap) {
#ifdef _WIN32
    const char *appdata = getenv("APPDATA");
    const char *userprof = getenv("USERPROFILE");
    int n;

    if (appdata && *appdata)
        n = snprintf(dst, cap, "%s/projet-algo/theme", appdata);
    else if (userprof && *userprof)
        n = snprintf(dst, cap, "%s/.config/projet-algo/theme", userprof);
    else
        return false;
    return n > 0 && (size_t)n < cap;
#else
    const char *base = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    int n;

    if (base && *base)
        n = snprintf(dst, cap, "%s/projet-algo/theme", base);
    else if (home && *home)
        n = snprintf(dst, cap, "%s/.config/projet-algo/theme", home);
    else
        return false;
    return n > 0 && (size_t)n < cap;
#endif
}

static bool dossier_config(char *dst, size_t cap) {
#ifdef _WIN32
    const char *appdata = getenv("APPDATA");
    const char *userprof = getenv("USERPROFILE");
    int n;

    if (appdata && *appdata)
        n = snprintf(dst, cap, "%s/projet-algo", appdata);
    else if (userprof && *userprof)
        n = snprintf(dst, cap, "%s/.config/projet-algo", userprof);
    else
        return false;
    return n > 0 && (size_t)n < cap;
#else
    const char *base = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    int n;

    if (base && *base)
        n = snprintf(dst, cap, "%s/projet-algo", base);
    else if (home && *home)
        n = snprintf(dst, cap, "%s/.config/projet-algo", home);
    else
        return false;
    return n > 0 && (size_t)n < cap;
#endif
}

void theme_charger_config(void) {
    const char *env = getenv("PROJET_ALGO_THEME");
    char chemin[1024], ligne[128];
    FILE *f;

    if (env && *env) {
        theme_appliquer(theme_index_par_id(env));
        return;
    }
    if (!chemin_config(chemin, sizeof chemin)) {
        theme_appliquer(0);
        return;
    }
    f = fopen(chemin, "r");
    if (f == NULL) {
        theme_appliquer(0);
        return;
    }
    if (fgets(ligne, sizeof ligne, f) != NULL) {
        size_t len = strlen(ligne);
        while (len > 0 && (ligne[len - 1] == '\n' || ligne[len - 1] == '\r' ||
                           ligne[len - 1] == ' ' || ligne[len - 1] == '\t'))
            ligne[--len] = '\0';
        theme_appliquer(theme_index_par_id(ligne));
    } else {
        theme_appliquer(0);
    }
    fclose(f);
}

bool theme_sauver_config(void) {
    char chemin[1024], dossier[1024];
    FILE *f;

    if (!chemin_config(chemin, sizeof chemin)) return false;
    if (dossier_config(dossier, sizeof dossier)) {
        char copie[1024];
        char *p;

        snprintf(copie, sizeof copie, "%s", dossier);
        for (p = copie + 1; *p; p++) {
            if (*p == '/' || *p == '\\') {
                char sep = *p;
                *p = '\0';
                MKDIR_PORTABLE(copie);
                *p = sep;
            }
        }
        MKDIR_PORTABLE(copie);
    }
    f = fopen(chemin, "w");
    if (f == NULL) return false;
    fprintf(f, "%s\n", theme_courant()->identifiant);
    return fclose(f) == 0;
}
