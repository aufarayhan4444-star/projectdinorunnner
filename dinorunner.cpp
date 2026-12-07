#include <ncurses.h>
#include <vector>
#include <algorithm>
#include <fstream>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

// ---------- Suara (hanya aktif di Windows) ----------
void mainkanMusik(const char* file) {
#ifdef _WIN32
    PlaySoundA(file, NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
#else
    (void)file;
#endif
}
void stopMusik() {
#ifdef _WIN32
    PlaySoundA(NULL, 0, SND_PURGE);
#endif
}
void bunyi(int frek, int durasi) {
#ifdef _WIN32
    Beep(frek, durasi);
#else
    (void)frek; (void)durasi;   // di CoCalc/Linux: tanpa suara
#endif
}

// ---------- Highscore ----------
int muatTerbaik() {
    std::ifstream f("highscore_dino.txt");
    int b = 0;
    if (f >> b) return b;
    return 0;
}
void simpanTerbaik(int skor) {
    std::ofstream f("highscore_dino.txt");
    if (f.is_open()) f << skor;
}

// ---------- Gambar ASCII ----------
const char* DINO[5] = {
    "       ,------. ",
    "       | o    | ",
    " ,     |   ,--' ",
    " |\\___/   |_    ",
    "  \\______/      "
};
const char* KAKI[2] = { "    |_ |      ", "    | |_      " };
const int DINO_LEBAR = 15;

const char* BURUNG[2][2] = {
    { "  \\ /  ", "<(o)== " },
    { "<(o)== ", "  / \\  " }
};

const char* KAKTUS_ATAS   = " (#) ";
const char* KAKTUS_LENGAN = "_|#|_";
const char* KAKTUS_BATANG = " |#| ";

struct Rintangan {
    double x;
    int tinggi;
    int lebar;
    int y;
    bool burung;
};

void tulis(int baris, int kol, const char* s, int max_x, int max_y) {
    for (int i = 0; s[i]; i++) {
        int c = kol + i;
        if (s[i] != ' ' && c >= 0 && c < max_x && baris >= 0 && baris < max_y)
            mvaddch(baris, c, s[i]);
    }
}

void warna(int pasangan, bool on) {
    if (!has_colors()) return;
    if (on) attron(COLOR_PAIR(pasangan)); else attroff(COLOR_PAIR(pasangan));
}

// Tunggu sampai terminal cukup besar
// Return false jika pemain menekan Q
bool tungguUkuranTerminal(int minX, int minY) {
    int max_x, max_y;
    while (true) {
        getmaxyx(stdscr, max_y, max_x);
        if (max_x >= minX && max_y >= minY) return true;

        erase();
        mvprintw(0, 0, "Terminal terlalu kecil!");
        mvprintw(1, 0, "Sekarang: %dx%d", max_x, max_y);
        mvprintw(2, 0, "Minimal : %dx%d", minX, minY);
        mvprintw(3, 0, "Perbesar jendela / zoom-out (Ctrl+-)");
        mvprintw(4, 0, "Q: keluar");
        refresh();

        timeout(200);
        int ch = getch();
        if (ch == 'q' || ch == 'Q') { timeout(-1); return false; }
    }
}

bool mainkan() {
    if (!tungguUkuranTerminal(70, 24)) return false;

    int max_x, max_y;
    getmaxyx(stdscr, max_y, max_x);

    const int tanahBaris = max_y - 4;
    const int dinoX = 8;

    double h = 0, vy = 0;
    bool diTanah = true;
    std::vector<Rintangan> rintangan;
    int spawn = 40;
    long frame = 0;
    int skor = 0;
    int terbaik = muatTerbaik();
    bool hidup = true;

    nodelay(stdscr, TRUE);
    mainkanMusik("Musik/dino.wav");

    while (hidup) {
        int ch;
        while ((ch = getch()) != ERR) {
            if (ch == 'q' || ch == 'Q') { stopMusik(); return false; }
            if ((ch == ' ' || ch == KEY_UP || ch == 'w' || ch == 'W') && diTanah) {
                vy = 1.6;
                diTanah = false;
                bunyi(900, 30);
            }
        }

        if (!diTanah) {
            h += vy;
            vy -= 0.16;
            if (h <= 0) { h = 0; vy = 0; diTanah = true; }
        }

        double laju = std::min(2.5, 1.0 + skor / 150.0);

        spawn--;
        if (spawn <= 0) {
            if (skor > 100 && rand() % 3 == 0) {
                int y = (rand() % 2) ? 1 : 6;
                rintangan.push_back({(double)(max_x - 2), 2, 7, y, true});
            } else {
                rintangan.push_back({(double)(max_x - 2), 2 + rand() % 3, 5, 0, false});
            }
            spawn = 30 + rand() % 30;
        }
