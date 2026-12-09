//Author: Levi Amendt levi.amendt@gmail.com

#define TCGETS      0x5401
#define TCSETS      0x5402
#define TERMSIZE    0x5413

typedef struct {
    void (*handler)(int);
    unsigned long flags;
    void (*restorer)(void);
    unsigned long mask;
} sigaction;

static long sys0(long num) {
    long n;
    asm volatile("syscall": "=a"(n): "a"(num): "rcx", "r11", "memory");
    return n;
}

static long sys1(long num, long p1) {
    long n;
    asm volatile("syscall": "=a"(n): "a"(num), "D"(p1): "rcx", "r11", "memory");
    return n;
}

static long sys2(long num, long p1, long p2) {
    long n;
    asm volatile("syscall": "=a"(n): "a"(num), "D"(p1), "S"(p2): "rcx", "r11", "memory");
    return n;
}

static long sys3(long num, long p1, long p2, long p3) {
    long n;
    asm volatile("syscall": "=a"(n): "a"(num), "D"(p1), "S"(p2), "d"(p3): "rcx", "r11", "memory");
    return n;
}

static long sys4(long num, long p1, long p2, long p3, long p4) {
    long n;
    register long r10 asm("r10") = p4;
    asm volatile("syscall": "=a"(n): "a"(num), "D"(p1), "S"(p2), "d"(p3), "r"(r10): "rcx", "r11", "memory");
    return n;
}

static long write(char* str, long len, int fd) {
    long n;
    asm volatile("syscall": "=a"(n): "a"(1), "D"(fd), "S"(str), "d"(len): "rcx", "r11", "memory");
    return n;
}

static long read(char* buf, long len, int fd) {
    long n;
    asm volatile("syscall": "=a"(n): "a"(0), "D"(fd), "S"(buf), "d"(len): "rcx", "r11", "memory");
    buf[n] = '\0';
    return n;
}

static void exit() {
    asm volatile("syscall": : "a"(60), "D"(0): "rcx", "r11");
    return;
}

static long ioctl(int op, void* p) {
    long n;
    register long r10 asm("r10") = 0;
    register long r8 asm("r8") = 0;
    register long r9 asm("r9") = 0;
    asm volatile("syscall": "=a"(n): "a"(16), "D"(0), "S"(op), "d"(p), "r"(r10),"r"(r8),"r"(r9): "rcx", "r11", "memory");
    return n;
}

static void setSig(int sig, void(*handler)(int)) {
    long n;
    sigaction sa = {handler, 0x04000000, 0, 0};
    sys4(13,(long)sig,(long)&sa,0,8);
    return;
}

static int strlen(char* str) {
    int len = 0;
    for (; str[len] != '\0'; len++);
    return len;
}

static void prints(char* str) {
    write(str, strlen(str), 1);
}

static void printn(int num) {
    if (num < 0) {
        prints("-");
        num = -num;
    }
    char i = 11;
    char str[12];
    do {
        str[i--] = num % 10 + '0';
        num /= 10;
    } while (num);
    write(str + i + 1, 11 - i, 1);
    return;
}

static void printnSmall(int num) {
    char i = 4;
    char str[5];
    do {
        str[i--] = num % 10 + '0';
        num /= 10;
    } while (num);
    write(str + i + 1, 4 - i, 1);
    return;
}

static void rawToggle() {
    unsigned int termios[15];
    ioctl(TCGETS,termios);
    termios[3] ^= 0xb;
    termios[0] ^= 0x400;
    ioctl(TCSETS,termios);
}

static void getws(unsigned short ws[4]) {
    ioctl(TERMSIZE,ws);
}

static void setCurs(int x, int y) {
    prints("\x1b[");
    printnSmall(y);
    prints(";");
    printnSmall(x);
    prints("H");
}

static void alternateBuffer() {
    prints("\x1b[?1049h");
}

static void restoreBuffer() {
    prints("\x1b[?1049l");
}

static void clearScreen() {
    prints("\x1b[H");
}

static void resetCurs() {
    prints("\x1b[2J");
}

static char tok(char* buf, char* toks[]) {
    int tokI = 0;
    int whitespace = 1;
    while (*buf != '\0') {
        if (*buf <= ' ') {
            *buf = '\0';
            whitespace = 1;
        } else {
            if (whitespace) {
                toks[tokI++] = buf;
            }
            whitespace = 0;
        }
        buf++;
    }
    toks[tokI] = 0;
    return tokI;
}

static int strcmp(char* str1, char* str2) {
    int i = 0;
    while (str1[i] == str2[i] && str1[i] != '\0') {
        i++;
    }
    if (str1[i] == '\0') return 1;
    return 0;
}

static char* strcat(char* start, char* end) {
    char* s = start;
    while (*start != '\0') {
        start++;
    }
    while (*end != '\0') {
        *start = *end;
        start++; end++;
    }
    return s;
}

static void seed(unsigned int *rngState) {
    unsigned int lo, hi;
    asm volatile("rdtsc" : "=a"(lo), "=d"(hi));
    *rngState = lo ^ hi | 1;
    return;
}

static unsigned int rand(unsigned int *rngState) {
    *rngState ^= *rngState << 13;
    *rngState ^= *rngState >> 17;
    *rngState ^= *rngState << 5;
    return *rngState;
}