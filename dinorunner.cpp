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

        for (Rintangan& r : rintangan) r.x -= r.burung ? laju * 1.15 : laju;
        rintangan.erase(std::remove_if(rintangan.begin(), rintangan.end(),
                        [](const Rintangan& r) { return r.x < -8; }),
                        rintangan.end());

        for (const Rintangan& r : rintangan) {
            int ox = (int)r.x;
            int dh = (int)h;
            bool kena_x = ox <= dinoX + 8 && ox + r.lebar - 1 >= dinoX + 1;
            bool kena_y = dh <= r.y + r.tinggi - 1 && dh + 5 >= r.y;
            if (kena_x && kena_y) hidup = false;
        }

        frame++;
        skor = frame / 4;

        erase();
        mvprintw(1, 2, "Skor: %d   Terbaik: %d", skor, terbaik);
        mvprintw(2, 2, "SPASI / panah atas / W: lompat | Q: keluar");

        warna(4, true);
        mvhline(tanahBaris, 0, '=', max_x);
        for (int c = (int)(frame * laju) % 7; c < max_x; c += 7)
            mvaddch(tanahBaris + 1, max_x - 1 - c, '.');
        warna(4, false);

        for (const Rintangan& r : rintangan) {
            int ox = (int)r.x;
            if (r.burung) {
                warna(3, true);
                int sayap = (frame / 5) % 2;
                int atas = tanahBaris - r.y - 2;
                tulis(atas,     ox, BURUNG[sayap][0], max_x, max_y);
                tulis(atas + 1, ox, BURUNG[sayap][1], max_x, max_y);
                warna(3, false);
            } else {
                warna(2, true);
                for (int b = 0; b < r.tinggi; b++) {
                    const char* s = (b == 0) ? KAKTUS_ATAS
                                  : (b == 1) ? KAKTUS_LENGAN
                                  : KAKTUS_BATANG;
                    tulis(tanahBaris - r.tinggi + b, ox, s, max_x, max_y);
                }
                warna(2, false);
            }
        }

        int bawah = tanahBaris - 1 - (int)h;
        warna(1, true);
        for (int i = 0; i < 5; i++) tulis(bawah - 5 + i, dinoX, DINO[i], max_x, max_y);
        int kf = (diTanah && (frame / 3) % 2 == 0) ? 0 : 1;
        tulis(bawah, dinoX, KAKI[kf], max_x, max_y);
        warna(1, false);

        refresh();
        napms(30);
    }

    stopMusik();
    bunyi(200, 300);

    bool rekor = skor > terbaik;
    if (rekor) {
        simpanTerbaik(skor);
        terbaik = skor;
    }

    nodelay(stdscr, FALSE);
    mvprintw(max_y / 2 - 1, max_x / 2 - 5, "GAME OVER!");
    mvprintw(max_y / 2,     max_x / 2 - 12, "Skor: %d (Terbaik: %d)", skor, terbaik);
    if (rekor) mvprintw(max_y / 2 + 1, max_x / 2 - 5, "Rekor baru!");
    mvprintw(max_y / 2 + 2, max_x / 2 - 17, "R: main lagi | tombol lain: keluar");
    refresh();

    flushinp();
    int k = getch();
    return (k == 'r' || k == 'R');
}

int main() {
    srand(time(0));

#ifndef _WIN32
    setenv("ESCDELAY", "25", 1);   // supaya tombol panah tidak lag
#endif

    initscr();
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(1, COLOR_WHITE,  -1);
        init_pair(2, COLOR_GREEN,  -1);
        init_pair(3, COLOR_CYAN,   -1);
        init_pair(4, COLOR_YELLOW, -1);
    }

    while (mainkan()) {}

    endwin();
    return 0;
}
