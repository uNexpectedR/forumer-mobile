#include <jni.h>
#include <android/log.h>

#include <node.h>
#include <uv.h>

#include <dlfcn.h>

#include <cstdio>
#include <cstring>
#include <unistd.h>

static void note(const char *line) {
    __android_log_print(ANDROID_LOG_INFO, "ForumerMobile", "%s", line);
    char buf[512];
    int size = snprintf(buf, sizeof(buf), "%s\n", line);
    if (size > 0) write(STDERR_FILENO, buf, (size_t) size);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_bristinborah_forumer_NodeRuntime_startNodeWithArguments(
        JNIEnv *env,
        jclass /* cls */,
        jobjectArray arguments) {
    const jsize count = env->GetArrayLength(arguments);
    if (count < 5) {
        note("The phone runtime was started without its folders.");
        return 2;
    }

    jstring held[5];
    const char *values[5];
    for (jsize i = 0; i < 5; i++) {
        held[i] = (jstring) env->GetObjectArrayElement(arguments, i);
        values[i] = held[i] == nullptr ? nullptr : env->GetStringUTFChars(held[i], nullptr);
        if (values[i] == nullptr) {
            note("The phone runtime was started without its folders.");
            return 2;
        }
    }

    const char *script = values[1];
    const char *token = values[2];
    const char *project = values[3];
    const char *tmp = values[4];

    setenv("TMPDIR", tmp, 1);
    setenv("TMP", tmp, 1);
    setenv("TEMP", tmp, 1);
    setenv("HOME", project, 1);
    setenv("USER", "android", 1);
    Dl_info info;
    if (dladdr((void *) Java_com_bristinborah_forumer_NodeRuntime_startNodeWithArguments, &info) &&
        info.dli_fname) {
        char library_path[4096];
        snprintf(library_path, sizeof(library_path), "%s", info.dli_fname);
        char *slash = strrchr(library_path, '/');
        if (slash) {
            snprintf(slash + 1, sizeof(library_path) - (size_t) (slash + 1 - library_path), "libforumer_engine.so");
            setenv("FORUMER_ENGINE", library_path, 0);
        }
    }
    if (chdir(project) != 0) {
        note("This phone could not open the runtime folder.");
    }

    char log_path[4096];
    snprintf(log_path, sizeof(log_path), "%s/boot.log", project);
    FILE *log_file = fopen(log_path, "a");
    if (log_file != nullptr) {
        dup2(fileno(log_file), STDOUT_FILENO);
        dup2(fileno(log_file), STDERR_FILENO);
        setvbuf(stdout, nullptr, _IONBF, 0);
        setvbuf(stderr, nullptr, _IONBF, 0);
    }

    static char arg0[8];
    static char arg1[4096];
    static char arg2[80];
    snprintf(arg0, sizeof(arg0), "node");
    snprintf(arg1, sizeof(arg1), "%s", script);
    snprintf(arg2, sizeof(arg2), "%s", token);
    char *argv[] = {arg0, arg1, arg2};

    for (jsize i = 0; i < 5; i++) {
        env->ReleaseStringUTFChars(held[i], values[i]);
    }

    note("runtime starting");
    int code = node::Start(3, argv);
    char done[64];
    snprintf(done, sizeof(done), "runtime returned %d", code);
    note(done);
    return code;
}
