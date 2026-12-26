/* dravx leaves VEX upper-zero marks out of blocks until code that can make a
 * ZMM0-15 upper half nonzero first appears, then resets the code cache. Each
 * case runs in a fresh child: it builds a VEX write while no such code exists,
 * makes ZMM1's upper half nonzero one way, runs the VEX write again and
 * checks that ZMM1 bits 511:256 read as zero, as natively. */
#define _GNU_SOURCE
#include <cpuid.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <ucontext.h>
#include <unistd.h>

extern void vex_write(void);
extern void read_upper(uint8_t *out);
extern void first_load(uint8_t *buf, void *aux);
extern void first_merge(uint8_t *buf, void *aux);
extern void first_expand(uint8_t *buf, void *aux);
extern void first_ntload(uint8_t *buf, void *aux);
extern void first_bcast(uint8_t *buf, void *aux);
extern void first_insert(uint8_t *buf, void *aux);
extern void first_fault(uint8_t *buf, void *aux);
extern void xsave_hi256(uint8_t *area);
extern void first_xrstor(uint8_t *area, void *aux);

static uint8_t buf[64] __attribute__((aligned(64)));
static uint8_t area[8192] __attribute__((aligned(64)));
static uint8_t *bad;
static long page;
static unsigned hi256; /* offset of ZMM_Hi256 in the standard XSAVE format */

static void
on_segv(int sig, siginfo_t *si, void *ctx)
{
    if (mprotect(bad, page, PROT_READ | PROT_WRITE) != 0)
        _exit(9);
}

/* The handler leaves a nonzero ZMM1 upper half in the frame for sigreturn. */
static void
on_usr1(int sig, siginfo_t *si, void *ctx)
{
    uint8_t *fp = (uint8_t *)((ucontext_t *)ctx)->uc_mcontext.fpregs;
    if (*(uint32_t *)(fp + 464) != 0x46505853U)
        _exit(8);
    *(uint64_t *)(fp + 512) |= 0x40;
    memset(fp + hi256 + 32, 0x5a, 32);
}

static void
first_signal(uint8_t *b, void *aux)
{
    kill(getpid(), SIGUSR1);
}

/* The first pass restores a zero upper half, so every block after the XRSTOR
 * already exists without marks when the second pass restores a nonzero one. */
static int pass;

static void
first_xrstor_case(uint8_t *b, void *aux)
{
    xsave_hi256(area);
    *(uint64_t *)(area + 512) |= 0x40;
    memset(area + hi256 + 32, pass == 0 ? 0 : 0x5a, 32);
    first_xrstor(area, aux);
}

extern void xsavec_resolver(uint8_t *area);
extern void xrstor_resolver(uint8_t *area);

/* Offset of ZMM_Hi256 in the compacted image xsavec just wrote. */
static unsigned
compacted_hi256(void)
{
    uint64_t comp = *(uint64_t *)(area + 520);
    unsigned off = 576, a, b, c, d;
    for (int i = 2; i < 6; ++i) {
        if (!(comp >> i & 1))
            continue;
        __cpuid_count(0xd, i, a, b, c, d);
        off = ((c & 2) ? (off + 63) & ~63U : off) + a;
    }
    __cpuid_count(0xd, 6, a, b, c, d);
    return (c & 2) ? (off + 63) & ~63U : off;
}

/* An xsavec/xrstor round trip like ld.so's lazy-binding resolver, with ZMM1's
 * upper half restored from fill bytes and ZMM_Hi256 marked in use. When fill
 * is zero, nothing can be nonzero, so dravx must keep its marks off. */
static void
resolver_round_trip(int fill)
{
    memset(area, 0, 1024);
    xsavec_resolver(area);
    *(uint64_t *)(area + 512) |= 0x40;
    memset(area + compacted_hi256() + 32, fill, 32);
    xrstor_resolver(area);
}

static void
first_resolver(uint8_t *b, void *aux)
{
    resolver_round_trip(pass == 0 ? 0 : 0x5a);
}

static volatile int started, go;
static uint8_t thread_out[32];

/* Loops on the VEX write built before the other thread's first ZMM write,
 * then makes its own upper half nonzero and runs the VEX write again. */
static void *
looper(void *arg)
{
    while (!go) {
        vex_write();
        started = 1;
    }
    first_load(buf, NULL);
    vex_write();
    read_upper(thread_out);
    return NULL;
}

extern void count_spin(volatile int *go, uint64_t *out);
extern void linked_spin(volatile int *armed, long delay, long fire, uint8_t *buf, uint8_t *out);
extern void zmm_entry(volatile int *armed, long delay, long fire, uint8_t *buf, uint8_t *out);

static int upper_zero(const uint8_t *out);
static uint64_t counts[2];

static void *
counter(void *arg)
{
    count_spin(&go, counts);
    return NULL;
}

/* The other thread is suspended inside a block of VEX writes that was built
 * without marks; it must resume at the instruction where it stopped. */
static int
run_suspend_case(void)
{
    pthread_t t;
    if (pthread_create(&t, NULL, counter, NULL) != 0)
        return 7;
    usleep(200000);
    first_load(buf, NULL);
    usleep(100000);
    go = 1;
    pthread_join(t, NULL);
    return counts[0] == 40 * counts[1] ? 0 : 3;
}

extern void sys_spin(volatile int *go, uint64_t *trips);

#define STRESS_THREADS 32
static int pipe_fds[2];
static uint64_t spin_counts[STRESS_THREADS][2];

static void *
stress_thread(void *arg)
{
    long i = (long)arg;
    if (i % 4 == 0) {
        char c;
        return read(pipe_fds[0], &c, 1) == 1 ? NULL : (void *)7;
    }
    if (i % 4 == 1) {
        count_spin(&go, spin_counts[i]);
        return spin_counts[i][0] == 40 * spin_counts[i][1] ? NULL : (void *)3;
    }
    uint64_t trips = 0;
    uint8_t out[32];
    sys_spin(&go, &trips);
    first_load(buf, NULL);
    vex_write();
    read_upper(out);
    return upper_zero(out) && trips > 0 ? NULL : (void *)2;
}

/* Threads in syscall loops through d_r_dispatch, blocked in read() and
 * spinning in the cache while this thread does the first ZMM write; each
 * then makes its own upper half nonzero or checks where it resumed. */
static int
run_stress_case(void)
{
    pthread_t t[STRESS_THREADS];
    if (pipe(pipe_fds) != 0)
        return 7;
    for (long i = 0; i < STRESS_THREADS; ++i) {
        if (pthread_create(&t[i], NULL, stress_thread, (void *)i) != 0)
            return 7;
    }
    usleep(300000);
    first_load(buf, NULL);
    usleep(200000);
    go = 1;
    for (int i = 0; i < STRESS_THREADS; i += 4) {
        if (write(pipe_fds[1], "x", 1) != 1)
            return 7;
    }
    int rc = 0;
    for (int i = 0; i < STRESS_THREADS; ++i) {
        void *r;
        pthread_join(t[i], &r);
        if (r != NULL && rc == 0)
            rc = (int)(long)r;
    }
    return rc;
}

static volatile int armed, one = 1;
static uint8_t link_out[32], main_out[32];

static void *
linker(void *arg)
{
    /* The first pass builds every block; the second fires after a delay. */
    for (int fire = 0; fire < 2; ++fire)
        linked_spin(fire ? &armed : &one, fire ? 50000000L : 1, fire, buf, link_out);
    return NULL;
}

/* This thread builds the first ZMM block; the other thread then reaches it
 * through a link built earlier, without passing d_r_dispatch. check_flag.sh
 * runs this with failing resets to keep the block in the cache longer. */
static int
run_linked_case(void)
{
    pthread_t t;
    if (pthread_create(&t, NULL, linker, NULL) != 0)
        return 7;
    usleep(50000);
    armed = 1;
    void (*volatile entry)(volatile int *, long, long, uint8_t *, uint8_t *) = zmm_entry;
    entry(NULL, 0, 1, buf, main_out);
    pthread_join(t, NULL);
    return upper_zero(main_out) && upper_zero(link_out) ? 0 : 2;
}

static int
upper_zero(const uint8_t *out)
{
    for (int i = 0; i < 32; ++i) {
        if (out[i] != 0)
            return 0;
    }
    return 1;
}

static int
run_thread_case(void)
{
    pthread_t t;
    if (pthread_create(&t, NULL, looper, NULL) != 0)
        return 7;
    while (!started)
        ;
    first_load(buf, NULL);
    go = 1;
    pthread_join(t, NULL);
    return upper_zero(thread_out) ? 0 : 2;
}

/* Exit 0 on success, 1 if the nonzero upper half did not appear, 2 if the
 * VEX write did not zero it. */
static int
run_case(void (*first)(uint8_t *, void *), void *aux, int check_mid)
{
    uint8_t mid[32], out[32];
    for (pass = first == first_xrstor_case || first == first_resolver ? 0 : 1; pass < 2; ++pass) {
        vex_write();
        first(buf, aux);
        read_upper(mid);
        vex_write();
        read_upper(out);
        if (check_mid && memcmp(mid, buf + 32, 32) != 0)
            return 1;
        if (!upper_zero(out))
            return 2;
    }
    return 0;
}

static const struct {
    const char *name;
    void (*first)(uint8_t *, void *);
    int check_mid;
    int (*run)(void); /* runs the whole case instead */
} cases[] = {
    { "vmovdqu64 load", first_load, 1 },
    { "merge-masked load", first_merge, 1 },
    { "merge-masked expand from memory", first_expand, 1 },
    { "non-temporal load", first_ntload, 1 },
    { "512-bit broadcast", first_bcast, 1 },
    { "512-bit insert", first_insert, 1 },
    { "fault before the first ZMM write", first_fault, 1 },
    { "xrstor", first_xrstor_case, 0 },
    { "xsavec/xrstor like the ld.so resolver", first_resolver, 0 },
    { "handler edits the frame", first_signal, 0 },
    { "other thread loops on the VEX write", NULL, 0, run_thread_case },
    { "other thread suspended in a markerless block", NULL, 0, run_suspend_case },
    { "other thread reaches the first ZMM block through a link", NULL, 0, run_linked_case },
    { "32 threads in syscalls, read() and the cache", NULL, 0, run_stress_case },
};

/* check_flag.sh runs "zero" and "nonzero" alone and reads dravx's count of
 * ZMM upper halves going live: none for zero, one for nonzero. It runs
 * "linked" alone with resets that fail. */
static int
run_resolver_only(int fill)
{
    uint8_t out[32];
    for (int i = 0; i < 4; ++i) {
        vex_write();
        resolver_round_trip(fill);
        read_upper(out);
        if (upper_zero(out) != (fill == 0))
            return 1;
        vex_write();
        read_upper(out);
        if (!upper_zero(out))
            return 2;
    }
    /* Built with -z lazy, so this first call goes through the resolver. */
    return getppid() > 0 ? 0 : 3;
}

int
main(int argc, char **argv)
{
    unsigned a, c, d;
    __cpuid_count(0xd, 6, a, hi256, c, d);
    memset(buf, 0x5a, sizeof(buf));
    if (argc > 1 && strcmp(argv[1], "linked") == 0)
        return run_linked_case();
    if (argc > 1)
        return run_resolver_only(strcmp(argv[1], "zero") == 0 ? 0 : 0x5a);
    page = sysconf(_SC_PAGESIZE);
    bad = mmap(NULL, page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (bad == MAP_FAILED)
        return 1;
    struct sigaction sa = { 0 };
    sa.sa_sigaction = on_segv;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    sa.sa_sigaction = on_usr1;
    sigaction(SIGUSR1, &sa, NULL);
    int failed = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fflush(stdout);
        pid_t pid = fork();
        if (pid == 0) {
            if (cases[i].first == first_fault)
                mprotect(bad, page, PROT_NONE);
            _exit(cases[i].run != NULL ? cases[i].run()
                                       : run_case(cases[i].first, bad, cases[i].check_mid));
        }
        int status;
        if (pid < 0 || waitpid(pid, &status, 0) != pid)
            return 1;
        int rc = WIFEXITED(status) ? WEXITSTATUS(status) : 100 + WTERMSIG(status);
        printf("%s: %s", cases[i].name, rc == 0 ? "PASS\n" : "FAIL");
        if (rc == 1)
            printf(" (the upper half did not become nonzero)\n");
        else if (rc == 2)
            printf(" (the VEX write left the upper half nonzero)\n");
        else if (rc == 3)
            printf(" (the other thread resumed at the wrong instruction)\n");
        else if (rc != 0)
            printf(" (status %d)\n", rc);
        failed |= rc != 0;
    }
    return failed;
}
