#include "windows.h"
#include "survey/survey.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int failures;
static int checks;
static char report[8192];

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
    const char *text;
    int status;

    snprintf(dir, sizeof(dir), "/tmp/sk-survey-%ld", (long)getpid());
    mkdir(dir, 0700);
    snprintf(path_off, sizeof(path_off), "%s/off.log", dir);
    snprintf(path_on, sizeof(path_on), "%s/on.log", dir);
    snprintf(path_cap, sizeof(path_cap), "%s/cap.log", dir);
    snprintf(path_fault, sizeof(path_fault), "%s/fault.log", dir);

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
        check(strstr(text, "hits=2") != NULL, "the second hit at the same rva is written");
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

    setenv("SK_SURVEY_MAX", "1", 1);
    set_out(path_cap);
    status = run_child(body_cap);
    check(WIFSIGNALED(status) && WTERMSIG(status) == SIGTRAP, "the assert after the cap is not stepped past");
    text = slurp(path_cap);
    check(text != NULL && strstr(text, "survey stop reason=events") != NULL, "the report records why the run stopped");

    printf("SURVEY: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
