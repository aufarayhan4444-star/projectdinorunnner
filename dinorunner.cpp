#include <curses.h>                      
#include <vector>
#include <algorithm>
#include <fstream>
#include <cstdlib>
#include <ctime>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif                                   

// Menambahkan suara   
void mainkanMusik(const char* file) {
#ifdef _WIN32
    PlaySoundA(file, NULL, SND_FILENAME | SND_ASYNC | SND_LOOP | SND_NODEFAULT);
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
    beep();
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
// Dino: 4 baris badan + 1 baris kaki (2 frame), lebar 13
const char* DINO[4] = {
    "      ,---.  ",
    "  _   | o >> ",
    " \\ \\__|--'   ",
    "  \\_____/    "
};
const char* KAKI[2] = { "   /|  |_    ", "   |_  /|    " };
const int DINO_LEBAR = 13;

// Burung: 2 baris, lebar 7 (sayap naik / turun)
const char* BURUNG[2][2] = {
    { "  \\ /  ", "<(o)== " },
    { "<(o)== ", "  / \\  " }
};

// Kaktus: lebar 5, baris atas = kepala, baris ke-2 = lengan, sisanya batang
const char* KAKTUS_ATAS  = " (#) ";
const char* KAKTUS_LENGAN = "_|#|_";
const char* KAKTUS_BATANG = " |#| ";

struct Rintangan {
    double x;
    int tinggi;   // jumlah baris
    int lebar;    // jumlah kolom
    int y;        // jarak dari tanah (0 = kaktus, >0 = burung)
    bool burung;
};

// tulis teks, spasi dianggap transparan, aman di luar layar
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

// return true kalau pemain mau main lagi
bool mainkan() {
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
        // ----- input -----
        int ch;
        while ((ch = getch()) != ERR) {
            if (ch == 'q') { stopMusik(); return false; }
            if ((ch == ' ' || ch == KEY_UP || ch == 'w') && diTanah) {
                vy = 1.6;
                diTanah = false;
                bunyi(900, 30);
            }
        }

        // ----- fisika lompat -----
        if (!diTanah) {
            h += vy;
            vy -= 0.16;
            if (h <= 0) { h = 0; vy = 0; diTanah = true; }
        }

        double laju = std::min(2.5, 1.0 + skor / 150.0);

        // ----- munculkan rintangan -----
        spawn--;
        if (spawn <= 0) {
            if (skor > 100 && rand() % 3 == 0) {
                // burung: rendah (harus lompat) atau tinggi (lewat di bawahnya)
                int y = (rand() % 2) ? 1 : 5;
                rintangan.push_back({(double)(max_x - 2), 2, 7, y, true});
            } else {
                rintangan.push_back({(double)(max_x - 2), 2 + rand() % 3, 5, 0, false});
            }
            spawn = 30 + rand() % 30;
        }
