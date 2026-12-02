static size_t sk_wide_to_utf8(const WCHAR *wide, char *out, size_t capacity)
{
    size_t used = 0;
    for (const WCHAR *p = wide; *p; p++) {
        unsigned long cp = (unsigned long)*p;
        char encoded[4];
        size_t n;
        if (cp < 0x80) {
            encoded[0] = (char)cp;
            n = 1;
        } else if (cp < 0x800) {
            encoded[0] = (char)(0xC0 | (cp >> 6));
            encoded[1] = (char)(0x80 | (cp & 0x3F));
            n = 2;
        } else {
            encoded[0] = (char)(0xE0 | (cp >> 12));
            encoded[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
            encoded[2] = (char)(0x80 | (cp & 0x3F));
            n = 3;
        }
        if (used + n >= capacity)
            return 0;
        memcpy(out + used, encoded, n);
        used += n;
    }
    out[used] = 0;
    return used;
}

typedef struct sk_thread_arg {
    LPTHREAD_START_ROUTINE start;
    void *parameter;
} sk_thread_arg;

static void *sk_thread_trampoline(void *arg)
{
    sk_thread_arg *thread_arg = (sk_thread_arg *)arg;
    LPTHREAD_START_ROUTINE start = thread_arg->start;
    void *parameter = thread_arg->parameter;
    free(thread_arg);
    start(parameter);
    return NULL;
}

HANDLE CreateThread(void *attributes, SIZE_T stack_size, LPTHREAD_START_ROUTINE start, void *parameter, DWORD flags, DWORD *thread_id)
{
    (void)attributes; (void)stack_size; (void)flags; (void)thread_id;
    sk_handle *h = (sk_handle *)calloc(1, sizeof *h);
    sk_thread_arg *thread_arg = (sk_thread_arg *)malloc(sizeof *thread_arg);
    if (!h || !thread_arg) {
        free(h);
        free(thread_arg);
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    thread_arg->start = start;
    thread_arg->parameter = parameter;
    h->kind = 3;
    if (pthread_create(&h->thread, NULL, sk_thread_trampoline, thread_arg) != 0) {
        free(h);
        free(thread_arg);
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    return (HANDLE)h;
}

DWORD GetModuleFileNameW(HMODULE module, WCHAR *buffer, DWORD capacity)
{
    char path[PATH_MAX];
    (void)module;
    ssize_t got = readlink("/proc/self/exe", path, sizeof path - 1);
    if (got <= 0) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return 0;
    }
    path[got] = 0;
    DWORD used = 0;
    for (ssize_t i = 0; i < got && used + 1 < capacity; i++)
        buffer[used++] = (WCHAR)(unsigned char)path[i];
    buffer[used] = 0;
    return used;
}

static HANDLE sk_handle_new_file(int fd)
{
    sk_handle *h = (sk_handle *)calloc(1, sizeof *h);
    if (!h) {
        close(fd);
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    h->kind = 1;
    h->fd = fd;
    return (HANDLE)h;
}

static HANDLE sk_handle_new_event(BOOL manual_reset, BOOL initial_state)
{
    sk_handle *h = (sk_handle *)calloc(1, sizeof *h);
    if (!h) {
        SetLastError(ERROR_OUTOFMEMORY);
        return INVALID_HANDLE_VALUE;
    }
    h->kind = 2;
    h->manual = manual_reset ? 1 : 0;
    h->signaled = initial_state ? 1 : 0;
    pthread_mutex_init(&h->lock, NULL);
    pthread_cond_init(&h->cond, NULL);
    h->ready = 1;
    return (HANDLE)h;
}

static HANDLE sk_open_path(const char *path, DWORD access, DWORD disposition)
{
    int flags = O_RDONLY;
    if (access & GENERIC_WRITE)
        flags = O_RDWR | O_CREAT;
    if (access & GENERIC_READ)
        flags |= O_RDONLY;
    if (disposition == CREATE_ALWAYS)
        flags |= O_TRUNC;
    int fd = open(path, flags, 0644);
    if (fd < 0) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    return sk_handle_new_file(fd);
}

HANDLE CreateFileW(const WCHAR *name, DWORD access, DWORD share, void *security,
                   DWORD disposition, DWORD flags, HANDLE template_file)
{
    char path[PATH_MAX];
    (void)share; (void)security; (void)flags; (void)template_file;
    if (!sk_wide_to_utf8(name, path, sizeof path)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    return sk_open_path(path, access, disposition);
}

HANDLE CreateFileA(const char *name, DWORD access, DWORD share, void *security,
                   DWORD disposition, DWORD flags, HANDLE template_file)
{
    (void)share; (void)security; (void)flags; (void)template_file;
    if (!name) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    return sk_open_path(name, access, disposition);
}

BOOL ReadFile(HANDLE file, void *buffer, DWORD bytes, DWORD *bytes_read, OVERLAPPED *overlapped)
{
    if (!file || file == INVALID_HANDLE_VALUE) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    sk_handle *h = (sk_handle *)file;
    ssize_t got;
    if (overlapped) {
        off_t offset = (off_t)((unsigned long long)overlapped->Offset | ((unsigned long long)overlapped->OffsetHigh << 32));
        got = pread(h->fd, buffer, bytes, offset);
        overlapped->Internal = 0;
        overlapped->InternalHigh = (ULONG_PTR)(got > 0 ? got : 0);
    } else {
        got = read(h->fd, buffer, bytes);
    }
    if (got < 0) {
        SetLastError(ERROR_IO_PENDING);
        return FALSE;
    }
    if (bytes_read)
        bytes_read[0] = (DWORD)got;
    return TRUE;
}

BOOL GetOverlappedResult(HANDLE file, OVERLAPPED *overlapped, DWORD *transferred, BOOL wait)
{
    (void)file; (void)wait;
    if (transferred)
        transferred[0] = (DWORD)overlapped->InternalHigh;
    return TRUE;
}

BOOL GetFileSizeEx(HANDLE file, LARGE_INTEGER *size)
{
    sk_handle *h = (sk_handle *)file;
    if (!h || h->kind != 1) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    off_t end = lseek(h->fd, 0, SEEK_END);
    if (end < 0) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    size->QuadPart = (long long)end;
    return TRUE;
}

DWORD GetFileAttributesA(const char *path)
{
    struct stat st;
    if (!path || stat(path, &st) != 0) {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_FILE_ATTRIBUTES;
    }
    return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

typedef struct sk_find {
    DIR *dir;
    char dir_path[MAX_PATH];
    char glob[MAX_PATH];
} sk_find;

BOOL FindNextFileA(HANDLE find, WIN32_FIND_DATAA *found)
{
    sk_find *f = (sk_find *)find;
    struct dirent *entry;
    while ((entry = readdir(f->dir)) != NULL) {
        if (fnmatch(f->glob, entry->d_name, 0) != 0)
            continue;
        char full[2 * MAX_PATH + 2];
        snprintf(full, sizeof(full), "%s/%s", f->dir_path, entry->d_name);
        found->dwFileAttributes = GetFileAttributesA(full);
        snprintf(found->cFileName, sizeof(found->cFileName), "%s", entry->d_name);
        return TRUE;
    }
    SetLastError(ERROR_FILE_NOT_FOUND);
    return FALSE;
}

BOOL FindClose(HANDLE find)
{
    sk_find *f = (sk_find *)find;
    if (!f)
        return FALSE;
    closedir(f->dir);
    free(f);
    return TRUE;
}

HANDLE FindFirstFileA(const char *pattern, WIN32_FIND_DATAA *found)
{
    const char *slash = pattern ? strrchr(pattern, '/') : NULL;
    const char *back = pattern ? strrchr(pattern, '\\') : NULL;
    if (back && (!slash || back > slash))
        slash = back;
    sk_find *f = (sk_find *)calloc(1, sizeof(*f));
    if (!pattern || !f) {
        free(f);
        SetLastError(ERROR_INVALID_PARAMETER);
        return INVALID_HANDLE_VALUE;
    }
    if (slash) {
        snprintf(f->dir_path, sizeof(f->dir_path), "%.*s", (int)(slash - pattern), pattern);
        snprintf(f->glob, sizeof(f->glob), "%s", slash + 1);
    } else {
        snprintf(f->dir_path, sizeof(f->dir_path), ".");
        snprintf(f->glob, sizeof(f->glob), "%s", pattern);
    }
    f->dir = opendir(f->dir_path);
    if (!f->dir) {
        free(f);
        SetLastError(ERROR_FILE_NOT_FOUND);
        return INVALID_HANDLE_VALUE;
    }
    if (!FindNextFileA(f, found)) {
        FindClose(f);
        return INVALID_HANDLE_VALUE;
    }
    return f;
}

HANDLE CreateEventW(void *attributes, BOOL manual_reset, BOOL initial_state, const WCHAR *name)
{
    (void)attributes; (void)name;
    return sk_handle_new_event(manual_reset, initial_state);
}

BOOL SetEvent(HANDLE event)
{
    sk_handle *h = (sk_handle *)event;
    if (!h || h->kind != 2)
        return FALSE;
    pthread_mutex_lock(&h->lock);
    h->signaled = 1;
    pthread_cond_broadcast(&h->cond);
    pthread_mutex_unlock(&h->lock);
    return TRUE;
}

BOOL ResetEvent(HANDLE event)
{
    sk_handle *h = (sk_handle *)event;
    if (!h || h->kind != 2)
        return FALSE;
    pthread_mutex_lock(&h->lock);
    h->signaled = 0;
    pthread_mutex_unlock(&h->lock);
    return TRUE;
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds)
{
    sk_handle *h = (sk_handle *)handle;
    if (!h)
        return WAIT_FAILED;
    if (h->kind != 2)
        return WAIT_OBJECT_0;
    pthread_mutex_lock(&h->lock);
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    if (milliseconds != INFINITE) {
        deadline.tv_sec += (time_t)(milliseconds / 1000);
        deadline.tv_nsec += (long)(milliseconds % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
    }
    int rc = 0;
    while (!h->signaled && rc == 0) {
        if (milliseconds == INFINITE)
            rc = pthread_cond_wait(&h->cond, &h->lock);
        else
            rc = pthread_cond_timedwait(&h->cond, &h->lock, &deadline);
    }
    int result = h->signaled ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
    if (h->signaled && !h->manual)
        h->signaled = 0;
    pthread_mutex_unlock(&h->lock);
    return result;
}

BOOL CloseHandle(HANDLE handle)
{
    sk_handle *h = (sk_handle *)handle;
    if (!h || h == INVALID_HANDLE_VALUE)
        return TRUE;
    if (h->kind == 1) {
        close(h->fd);
    } else if (h->kind == 3) {
        pthread_join(h->thread, NULL);
    } else if (h->kind == 2 && h->ready) {
        pthread_mutex_destroy(&h->lock);
        pthread_cond_destroy(&h->cond);
    }
    free(h);
    return TRUE;
}

int _snprintf(char *buffer, size_t count, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, count, format, args);
    va_end(args);
    return written;
}

int wsprintfA(char *buffer, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, 1024, format, args);
    va_end(args);
    return written;
}

int _snprintf_s(char *buffer, size_t sizeOfBuffer, size_t count, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int written = vsnprintf(buffer, sizeOfBuffer ? sizeOfBuffer - 1 : 0, format, args);
    va_end(args);
    (void)count;
    return written;
}
