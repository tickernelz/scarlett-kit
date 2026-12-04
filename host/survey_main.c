#include "windows.h"
#include "survey/survey.h"

#include <dirent.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int failures;
static int checks;
static char report[262144];

static void check(int ok, const char *what)
{
    checks += 1;
    if (!ok) {
        failures += 1;
        printf("SURVEY FAIL: %s\n", what);
    }
}

__attribute__((noinline)) static void site_a(void)
{
    __asm__ volatile("int3");
}

__attribute__((noinline)) static void site_b(void)
{
    __asm__ volatile("int3");
}

static void body_off_note(void)
{
    if (sk_survey_attach() != 0)
        _exit(7);
    sk_survey_note(SK_SURVEY_REFUSE, "must not be written", 0x1000, 0);
}

static void body_off_assert(void)
{
    if (sk_survey_attach() != 0)
        _exit(7);
    site_a();
}

static void body_on(void)
{
    if (sk_survey_attach() != 1)
        _exit(7);
    site_a();
    site_a();
    sk_survey_note(SK_SURVEY_REFUSE, "apply desc A", 0x2200, 0x80004001);
    sk_survey_note(SK_SURVEY_REFUSE, "apply desc A", 0x2200, 0x80004001);
    sk_survey_note(SK_SURVEY_REFUSE, "apply desc B", 0x2200, 0xffffffffffffffffULL);
}

static void body_fault(void)
{
    if (sk_survey_attach() != 1)
        _exit(7);
    freopen("/dev/null", "w", stderr);
    *(volatile int *)0 = 1;
}

static void body_dedupe(void)
{
    if (sk_survey_attach() != 1)
        _exit(7);
    sk_survey_note(SK_SURVEY_LOG, "[kit] heap dead at 0x1234", 0, 0);
    sk_survey_note(SK_SURVEY_LOG, "[kit] heap dead at 0x5678", 0, 0);
    sk_survey_note(SK_SURVEY_LOG, "[kit] heap alive", 0, 0);
    sk_survey_note(SK_SURVEY_LOG, "[kit] heap bad", 0, 0);
    sk_survey_note(SK_SURVEY_LOG, "[kit] heap dead", 0, 0);
}

static void body_seconds(void)
{
    if (sk_survey_attach() != 1)
        _exit(7);
    usleep(200000);
    site_a();
}

static void body_seen_after_logs(void)
{
    int i;
    char label[80];
    if (sk_survey_attach() != 1)
        _exit(7);
    for (i = 0; i < 120; ++i) {
        snprintf(label, sizeof(label), "[kit] line kind %c%c payload %x",
            (char)('g' + i / 20), (char)('g' + i % 20), i * 7);
        sk_survey_note(SK_SURVEY_LOG, label, 0, 0);
    }
    sk_survey_note(SK_SURVEY_SEEN, "exception in the image", 0x2000, 0xc000001d);
}

static void body_assert_after_logs(void)
{
    int i;
    char label[80];
    if (sk_survey_attach() != 1)
        _exit(7);
    for (i = 0; i < 600; ++i) {
        snprintf(label, sizeof(label), "[kit] flood %c%c%c", (char)('a' + (i / 676) % 26),
            (char)('a' + (i / 26) % 26), (char)('a' + i % 26));
        sk_survey_note(SK_SURVEY_LOG, label, 0, 0);
    }
    snprintf(label, sizeof(label), "[kit] flood aaa");
    sk_survey_note(SK_SURVEY_LOG, label, 0, 0);
    site_a();
}

static void body_cap(void)
{
    if (sk_survey_attach() != 1)
        _exit(7);
    site_a();
    site_b();
}

static int run_child(void (*body)(void))
{
    pid_t pid = fork();
    int status = 0;
    if (pid == 0) {
        body();
        _exit(0);
    }
    if (pid < 0)
        return -1;
    if (waitpid(pid, &status, 0) != pid)
        return -1;
    return status;
}

static const char *slurp(const char *path)
{
    FILE *file = fopen(path, "rb");
    size_t got;
    if (!file)
        return NULL;
    got = fread(report, 1, sizeof(report) - 1, file);
    report[got] = 0;
    fclose(file);
    return report;
}

static int frame_count(const char *text)
{
    const char *at = strstr(text, "frames=");
    if (!at)
        return -1;
    return atoi(at + 7);
}

static int count_str(const char *text, const char *needle)
{
    int n = 0;
    size_t len = strlen(needle);
    const char *at = text;
    while ((at = strstr(at, needle)) != NULL) {
        n += 1;
        at += len;
    }
    return n;
}

static void remove_tree(const char *dir)
{
    DIR *d = opendir(dir);
    struct dirent *entry;
    if (!d)
        return;
    while ((entry = readdir(d)) != NULL) {
        char path[192];
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        snprintf(path, sizeof(path), "%s/%s", dir, entry->d_name);
        remove(path);
    }
    closedir(d);
    rmdir(dir);
}

static void set_out(const char *path)
{
    setenv("SK_SURVEY_OUT", path, 1);
}

int main(void)
{
    char dir[128];
    char path_off[192];
    char path_on[192];
    char path_cap[192];
    char path_fault[192];
    char path_sec[192];
    char path_dedupe[192];
    char path_seen[192];
    char path_assert[192];
    const char *text;
    int status;

    snprintf(dir, sizeof(dir), "/tmp/sk-survey-%ld", (long)getpid());
    mkdir(dir, 0700);
    snprintf(path_off, sizeof(path_off), "%s/off.log", dir);
    snprintf(path_on, sizeof(path_on), "%s/on.log", dir);
    snprintf(path_cap, sizeof(path_cap), "%s/cap.log", dir);
    snprintf(path_fault, sizeof(path_fault), "%s/fault.log", dir);
    snprintf(path_sec, sizeof(path_sec), "%s/sec.log", dir);
    snprintf(path_dedupe, sizeof(path_dedupe), "%s/dedupe.log", dir);
    snprintf(path_seen, sizeof(path_seen), "%s/seen.log", dir);
    snprintf(path_assert, sizeof(path_assert), "%s/assert.log", dir);

    unsetenv("SK_SURVEY");
    unsetenv("SK_SURVEY_MAX");
    set_out(path_off);
    status = run_child(body_off_note);
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "the recorder reports inactive with SK_SURVEY unset");
    check(slurp(path_off) == NULL, "no report file is created with SK_SURVEY unset");

    status = run_child(body_off_assert);
    check(WIFSIGNALED(status) && WTERMSIG(status) == SIGTRAP, "int3 still kills the process with SK_SURVEY unset");
    check(slurp(path_off) == NULL, "a killed process leaves no report file with SK_SURVEY unset");

    setenv("SK_SURVEY", "1", 1);
    setenv("SK_SURVEY_MAX", "8", 1);
    setenv("SK_SURVEY_SKIPS", "2", 1);
    setenv("SK_SURVEY_SECONDS", "60", 1);
    set_out(path_on);
    status = run_child(body_on);
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "int3 inside the image is stepped past with SK_SURVEY=1");
    if (!(WIFEXITED(status) && WEXITSTATUS(status) == 0))
        printf("  status raw=0x%x exited=%d exit=%d signalled=%d signal=%d\n", status, WIFEXITED(status), WEXITSTATUS(status), WIFSIGNALED(status), WTERMSIG(status));
    text = slurp(path_on);
    check(text != NULL, "the report file exists after a survey run");
    if (text) {
        check(strstr(text, "survey start owner=host") != NULL, "the report opens with an owner-tagged start line");
        check(strstr(text, "veh=1") != NULL, "the start line records the installed vectored handler");
        check(strstr(text, "kind=assert") != NULL, "the assert is recorded");
        check(strstr(text, "hits=1") != NULL, "the first assert hit is written");
        check(strstr(text, "hits=2 site=") != NULL, "the second hit at the same rva is written");
        check(strstr(text, "bytes=cc") != NULL, "the assert line carries the int3 byte at the site");
        check(frame_count(text) > 0, "the assert line carries a stack walk");
        check(strstr(text, "kind=refuse") != NULL, "a kit refusal is recorded");
        check(strstr(text, "label=apply desc A") != NULL, "the refusal keeps the kit label");
        check(strstr(text, "label=apply desc B") != NULL, "a second refusal keeps its own label");
        check(strstr(text, "value=0xffffffffffffffff") != NULL, "the refusal carries the returned value");
    }

    setenv("SK_SURVEY_MAX", "8", 1);
    set_out(path_fault);
    status = run_child(body_fault);
    check(!(WIFEXITED(status) && WEXITSTATUS(status) == 0), "a fault inside the image still ends the process under survey");
    text = slurp(path_fault);
    check(text != NULL && strstr(text, "kind=fault") != NULL, "the fault site is recorded in the report");

    setenv("SK_SURVEY_MAX", "8", 1);
    setenv("SK_SURVEY_SECONDS", "1", 1);
    set_out(path_sec);
    status = run_child(body_seconds);
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "an int3 after the configured window is still stepped past");
    setenv("SK_SURVEY_SECONDS", "600", 1);

    set_out(path_dedupe);
    status = run_child(body_dedupe);
    text = slurp(path_dedupe);
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "log notes are recorded");
    check(text != NULL && strstr(text, "[kit] heap dead at 0x1234") != NULL, "the first log label is kept");
    check(text != NULL && strstr(text, "0x5678") == NULL, "a second line differing only in hex folds into the first slot");
    check(text != NULL && strstr(text, "hits=2 label=[kit] heap dead at 0x1234") != NULL, "the folded log slot reports hits=2");
    check(text != NULL && strstr(text, "[kit] heap alive") != NULL, "a different log text is its own slot");
    check(text != NULL && strstr(text, "label=[kit] heap bad") != NULL, "a label differing in letters past f keeps its own slot");
    check(text != NULL && strstr(text, "hits=1 label=[kit] heap dead value=") != NULL, "a label differing only in letters a-f keeps its own slot");

    set_out(path_seen);
    status = run_child(body_seen_after_logs);
    text = slurp(path_seen);
    check(text != NULL && strstr(text, "note kind=seen") != NULL, "a seen note is recorded after many log slots");
    check(text != NULL && count_str(text, "kind=log") == 120, "each distinct log label keeps its own slot");

    set_out(path_assert);
    status = run_child(body_assert_after_logs);
    text = slurp(path_assert);
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "an int3 is still stepped past after the log budget is exhausted");
    check(text != NULL && strstr(text, "kind=assert") != NULL, "the assert is recorded after the log budget is exhausted");
    check(text != NULL && strstr(text, "survey drop kind=log") != NULL, "the log budget writes one drop line");
    check(text != NULL && strstr(text, "hits=2 label=[kit] flood aaa") != NULL,
        "an existing log label still counts hits after the budget is exhausted");

    setenv("SK_SURVEY_MAX", "1", 1);
    set_out(path_cap);
    status = run_child(body_cap);
    check(WIFSIGNALED(status) && WTERMSIG(status) == SIGTRAP, "the assert after the cap is not stepped past");
    text = slurp(path_cap);
    check(text != NULL && strstr(text, "survey stop reason=events") != NULL, "the report records why the run stopped");

    remove_tree(dir);

    printf("SURVEY: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
