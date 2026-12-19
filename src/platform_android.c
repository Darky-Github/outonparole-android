// Android glue that does not belong to the game: logcat output for printf/fprintf
#ifdef __ANDROID__
#include <android/log.h>
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static int pfd[2];

static void *pump(void *u)
{
    char buf[1024];
    ssize_t n;
    while ((n = read(pfd[0], buf, sizeof buf - 1)) > 0) {
        if (buf[n - 1] == '\n') n--;
        buf[n] = 0;
        __android_log_write(ANDROID_LOG_INFO, "OutOnParole", buf);
    }
    return NULL;
}

// stdout and stderr go nowhere on Android; send them to logcat (adb logcat -s OutOnParole)
void android_redirect_stdio(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    if (pipe(pfd) != 0) return;
    dup2(pfd[1], STDOUT_FILENO);
    dup2(pfd[1], STDERR_FILENO);
    pthread_t t;
    if (pthread_create(&t, NULL, pump, NULL) == 0) pthread_detach(t);
}
#endif
