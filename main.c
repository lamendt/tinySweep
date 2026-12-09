//Author: Levi Amendt levi.amendt@gmail.com

#include "tinyLib.c"

#define USEARGS //comment this out if you don't need command line args

#ifdef USEARGS

char* args;

    __attribute__((section(".text.startup"), naked, noreturn))
void _start(void) {
    asm volatile(
        "pop %%rax\n\t" // rax = rsp + 8 = &argv
        "pop %%rax\n\t"
        "pop %%rax\n\t"
        "mov %%rax, %0\n\t"
        "call main\n\t"
        : "=m"(args)
    );
    exit();
    __builtin_unreachable();
}

#else

static void main();

__attribute__((section(".text.startup"), noreturn))
void _start(void) {
    main();
    exit();
    __builtin_unreachable();
} 

#endif

typedef enum : unsigned char {
    MINE = 9,
    FLAGGED = 0x40,
    CLEARED = 0x80,
    MASK = 0x0f,
} state;

static void generateGrid();
static void flag(int x, int y);
static void clear(int x, int y);
static void render(int x, int y);
static void forAdjacent(int x, int y, void (*func)(int,int));

state grid[480];
int gridx = 16, gridy = 16;
int cursx = 0, cursy = 0;
int numMines = 40;
int toClear = 216;
unsigned short ws[4];
unsigned int rng;

#define BUF_SIZE 8
char inputBuf[BUF_SIZE];

void main() {
    switch (*args)
    {
    case 'b':
        gridx = 9;
        gridy = 9;
        numMines = 10;
        toClear = 71;
        break;
    case 'e':
        gridx = 30;
        gridy = 16;
        numMines = 99;
        toClear = 381;
    }
    alternateBuffer();
    clearScreen();
    rawToggle();
    seed(&rng);

    generateGrid();

    while (toClear > 0) {
        setCurs(cursx*2+1,cursy+1);
        read(inputBuf,BUF_SIZE,0);
        switch (inputBuf[0]) {
        case '\x1b':
            switch (inputBuf[2]) {
            case 'D':
                if (cursx > 0) cursx--;
                break;
            case 'C':
                if (cursx < gridx - 1) cursx++;
                break;
            case 'A':
                if (cursy > 0) cursy--;
                break;
            default:
                if (cursy < gridy - 1) cursy++;
            }
            break;
        case '1':
            clear(cursx,cursy);
            break;
        case '2':
            flag(cursx,cursy);
        }
    }
    rawToggle();
    restoreBuffer();
}

void generateGrid() {
    for (int m = 0; m < numMines; m++) {
        int i;
        do {
            i = rand(&rng) % (gridx * gridy);
        } while (grid[i] == MINE);
        grid[i] = MINE;
    }
    for (int i = 0; i < gridx * gridy; i++) {
        render(i%gridx,i/gridx);
        char adjmines = 0;
        if (grid[i] != MINE) {
            for (int offx = -1; offx <= 1; offx++) {
                for (int offy = -gridx; offy <= gridx; offy += gridx) {
                    int nextx = i%gridx + offx;
                    int nexty = i/gridx + offy/gridx;
                    if (nextx >= 0 && nextx < gridx && nexty >= 0 && nexty < gridy && grid[i+offx+offy] == MINE) adjmines++;
                }
            }
            grid[i] = adjmines;
        }
    }
}

void flag(int x, int y) {
    grid[x + y*gridx] ^= FLAGGED;
    render(x, y);
}

void clear(int x, int y) {
    int idx = x + y*gridx;
    if ((grid[idx] & MASK) == MINE) {
        toClear = 0;
        return;
    }
    if (!(grid[idx] & (FLAGGED | CLEARED))) { 
        grid[idx] = CLEARED | grid[idx];
        toClear--;
        render(x, y);
        if ((grid[idx] & MASK) == 0) {
            for (int offx = -1; offx <= 1; offx++) {
                for (int offy = -1; offy <= 1; offy++) {
                    int nextx = x + offx;
                    int nexty = y + offy;
                    if (nextx >= 0 && nextx < gridx && nexty >= 0 && nexty < gridy) clear(x + offx, y + offy);
                }
            }
        }
    }
}

void render(int x, int y) {
    state tile = grid[x + y*gridx];
    setCurs(x*2 + 1,y + 1);
    if (tile & CLEARED) {
        if ((tile & MASK) == 0) {
            prints(" ");
            return;
        }
        prints("\x1b[34m");
        printnSmall(tile & MASK);
    }
    else if (tile & FLAGGED) {
        prints("\x1b[31m$");
    }
    else {
        prints("\x1b[m=");
    }
}

void forAdjacent(int x, int y, void (*func)(int,int)) {
    int idx = x + y*gridx;
    for (int offx = -1; offx <= 1; offx++) {
        for (int offy = -1; offy <= 1; offy++) {
            int nextx = x + offx;
            int nexty = y + offy;
            if (nextx >= 0 && nextx < gridx && nexty >= 0 && nexty < gridy) func(x+offx,y+offy);
        }
    }
}