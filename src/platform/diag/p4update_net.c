/* The update check's transport (p4update.h): one HTTPS GET with no state. No library is linked for it.
 *   Windows : WinHTTP, loaded from the system folder when the check runs (a system without it just gets no answer).
 *   Linux, macOS: the system's `curl`, started without a shell, with a clean environment, killed when the check is cancelled.
 *   Android : not used; the launcher asks through HttpURLConnection (UpdateCheck.java).
 * Every failure, including "no network" and "no curl", is the same quiet -1. */
#include "p4update.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(_WIN32)

#include <windows.h>
#include <winhttp.h>

typedef HINTERNET(WINAPI *OpenFn)(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD);
typedef HINTERNET(WINAPI *ConnectFn)(HINTERNET, LPCWSTR, INTERNET_PORT, DWORD);
typedef HINTERNET(WINAPI *OpenRequestFn)(HINTERNET, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR *, DWORD);
typedef BOOL(WINAPI *TimeoutsFn)(HINTERNET, int, int, int, int);
typedef BOOL(WINAPI *HeadersFn)(HINTERNET, LPCWSTR, DWORD, DWORD);
typedef BOOL(WINAPI *SendFn)(HINTERNET, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR);
typedef BOOL(WINAPI *ReceiveFn)(HINTERNET, LPVOID);
typedef BOOL(WINAPI *QueryFn)(HINTERNET, DWORD, LPCWSTR, LPVOID, LPDWORD, LPDWORD);
typedef BOOL(WINAPI *ReadFn)(HINTERNET, LPVOID, DWORD, LPDWORD);
typedef BOOL(WINAPI *CloseFn)(HINTERNET);
typedef BOOL(WINAPI *SetOptionFn)(HINTERNET, DWORD, LPVOID, DWORD);

static void *proc(HMODULE m, const char *name)
{
    return (void *)(void (*)(void))GetProcAddress(m, name);
}

int p4update_net_fetch(const char *url, char *body, size_t cap, size_t *len)
{
    HMODULE dll;
    OpenFn open_session;
    ConnectFn connect;
    OpenRequestFn open_request;
    TimeoutsFn timeouts;
    HeadersFn headers;
    SendFn send;
    ReceiveFn receive;
    QueryFn query;
    ReadFn read;
    CloseFn close;
    SetOptionFn set_option;
    HINTERNET session = NULL, conn = NULL, request = NULL;
    wchar_t host[128], path[512];
    const char *p;
    size_t hn = 0, pn = 0;
    int rc = -1;
    DWORD status = 0, size = sizeof status, got;

    *len = 0;
    if (strncmp(url, "https://", 8) != 0) {
        return -1;
    }
    p = url + 8;
    while (*p != '\0' && *p != '/' && hn + 1 < sizeof host / sizeof host[0]) {
        host[hn++] = (wchar_t)(unsigned char)*p++;
    }
    host[hn] = L'\0';
    while (*p != '\0' && pn + 1 < sizeof path / sizeof path[0]) {
        path[pn++] = (wchar_t)(unsigned char)*p++;
    }
    path[pn] = L'\0';
    if (hn == 0 || pn == 0 || *p != '\0') {
        return -1;
    }
    dll = LoadLibraryExW(L"winhttp.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (dll == NULL) {
        return -1;
    }
    open_session = (OpenFn)proc(dll, "WinHttpOpen");
    connect = (ConnectFn)proc(dll, "WinHttpConnect");
    open_request = (OpenRequestFn)proc(dll, "WinHttpOpenRequest");
    timeouts = (TimeoutsFn)proc(dll, "WinHttpSetTimeouts");
    headers = (HeadersFn)proc(dll, "WinHttpAddRequestHeaders");
    send = (SendFn)proc(dll, "WinHttpSendRequest");
    receive = (ReceiveFn)proc(dll, "WinHttpReceiveResponse");
    query = (QueryFn)proc(dll, "WinHttpQueryHeaders");
    read = (ReadFn)proc(dll, "WinHttpReadData");
    close = (CloseFn)proc(dll, "WinHttpCloseHandle");
    set_option = (SetOptionFn)proc(dll, "WinHttpSetOption");
    if (!open_session || !connect || !open_request || !timeouts || !headers || !send || !receive || !query || !read || !close || !set_option) {
        FreeLibrary(dll);
        return -1;
    }
    session = open_session(L"Izanagi-update-check", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == NULL) {
        session = open_session(L"Izanagi-update-check", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (session != NULL) {
        timeouts(session, 6000, 6000, 6000, 8000); /* resolve, connect, send, receive: a read ends well inside the cancel poll */
        conn = connect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    }
    if (conn != NULL) {
        request = open_request(conn, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    }
    if (request != NULL) {
        DWORD no_cookies = WINHTTP_DISABLE_COOKIES;

        set_option(request, WINHTTP_OPTION_DISABLE_FEATURE, &no_cookies, sizeof no_cookies);
        headers(request, L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28", (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);
        if (p4update_cancelled()) {
            rc = -2;
        } else if (send(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && receive(request, NULL) &&
                   query(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) &&
                   status == 200) {
            rc = 0;
            while (rc == 0) {
                if (p4update_cancelled()) {
                    rc = -2;
                    break;
                }
                got = 0;
                if (*len + 1 >= cap || !read(request, body + *len, (DWORD)(cap - 1 - *len > 16384 ? 16384 : cap - 1 - *len), &got)) {
                    break; /* full, or a read error: what arrived so far is parsed (the tag comes first); a broken read before any byte is no answer */
                }
                if (got == 0) {
                    break;
                }
                *len += got;
            }
            if (rc == 0 && *len == 0) {
                rc = -1;
            }
        }
    }
    if (request != NULL) {
        close(request);
    }
    if (conn != NULL) {
        close(conn);
    }
    if (session != NULL) {
        close(session);
    }
    FreeLibrary(dll);
    if (cap > 0) {
        body[*len < cap ? *len : cap - 1] = '\0';
    }
    return rc;
}

#elif defined(__ANDROID__) || (defined(__APPLE__) && TARGET_OS_IPHONE)

int p4update_net_fetch(const char *url, char *body, size_t cap, size_t *len)
{
    (void)url;
    (void)body;
    (void)cap;
    *len = 0;
    return -1; /* the launcher's UpdateCheck.java asks on Android */
}

#else

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef __APPLE__
#include <crt_externs.h>
#define environ (*_NSGetEnviron())
#else
extern char **environ;
#endif

/* The environment without the loader's variables: an AppImage sets LD_LIBRARY_PATH to its own libraries, which a system curl must not load. */
static char **clean_environment(void)
{
    size_t n = 0, o = 0;
    char **env;

    while (environ != NULL && environ[n] != NULL) {
        n++;
    }
    env = calloc(n + 1, sizeof *env);
    if (env == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < n; i++) {
        if (strncmp(environ[i], "LD_", 3) != 0 && strncmp(environ[i], "DYLD_", 5) != 0) {
            env[o++] = environ[i];
        }
    }
    return env;
}

int p4update_net_fetch(const char *url, char *body, size_t cap, size_t *len)
{
    int fds[2];
    pid_t pid = -1;
    posix_spawn_file_actions_t actions;
    char **env;
    int rc = -1, status = 0, spawned;
    char *const argv[] = {"curl", "--silent", "--fail", "--max-time", "12", "--connect-timeout", "6", "--proto", "=https", "--max-filesize", "1048576",
                          "--header", "Accept: application/vnd.github+json", "--header", "User-Agent: Izanagi-update-check", "--header",
                          "X-GitHub-Api-Version: 2022-11-28", "--", (char *)url, NULL};

    *len = 0;
    if (pipe(fds) != 0) {
        return -1;
    }
    fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    env = clean_environment();
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
    posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    spawned = env != NULL ? posix_spawnp(&pid, "curl", &actions, NULL, argv, env) : -1;
    posix_spawn_file_actions_destroy(&actions);
    free(env);
    close(fds[1]);
    if (spawned != 0) {
        close(fds[0]);
        return -1; /* no curl: quiet */
    }
    for (;;) {
        struct pollfd pfd = {fds[0], POLLIN, 0};
        int ready;

        if (p4update_cancelled()) {
            kill(pid, SIGTERM); /* only the child this call started */
            rc = -2;
            break;
        }
        ready = poll(&pfd, 1, 100);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (ready < 0) {
            break;
        }
        if (ready > 0) {
            ssize_t got = read(fds[0], body + *len, cap - 1 - *len);

            if (got <= 0) {
                rc = got == 0 ? 0 : -1;
                break;
            }
            *len += (size_t)got;
            if (*len + 1 >= cap) {
                rc = 0; /* a long answer: the tag is in its first bytes */
                kill(pid, SIGTERM);
                break;
            }
        }
    }
    close(fds[0]);
    if (rc != -2) {
        for (;;) {
            if (waitpid(pid, &status, 0) >= 0 || errno != EINTR) {
                break;
            }
        }
    } else {
        waitpid(pid, &status, 0);
    }
    if (rc == 0 && *len + 1 < cap && !(WIFEXITED(status) && WEXITSTATUS(status) == 0)) {
        rc = -1; /* curl says the transfer failed: no answer (an HTTP error status ends here too, as --fail asks) */
    }
    if (rc == 0 && *len == 0) {
        rc = -1;
    }
    body[*len < cap ? *len : cap - 1] = '\0';
    return rc;
}

#endif
