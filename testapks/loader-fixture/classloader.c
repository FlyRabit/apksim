// Loaded by the gaps fixture's no-library case in a temporary copy of its APK.
#include <jni.h>
#include <stdarg.h>
#include <stddef.h>

static jobject loader_v(JNIEnv *env, jclass receiver, jclass owner, jmethodID get, ...) {
  va_list args;
  va_start(args, get);
  jobject result = owner ? (*env)->CallNonvirtualObjectMethodV(env, receiver, owner, get, args)
                         : (*env)->CallObjectMethodV(env, receiver, get, args);
  va_end(args);
  return result;
}

static jint fail(JNIEnv *env, const char *why) {
  if (!(*env)->ExceptionCheck(env)) {
    jclass main = (*env)->FindClass(env, "dev/apksim/gapsfixture/Main");
    jmethodID say = main ? (*env)->GetStaticMethodID(env, main, "say", "(Ljava/lang/String;)V") : NULL;
    if (say) {
      jstring message = (*env)->NewStringUTF(env, why);
      if (message) (*env)->CallStaticVoidMethod(env, main, say, message);
    }
  }
  return JNI_ERR;
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
  JNIEnv *env;
  if ((*vm)->GetEnv(vm, (void **)&env, JNI_VERSION_1_6) != JNI_OK) return JNI_ERR;
  jclass thread = (*env)->FindClass(env, "android/app/ActivityThread");
  if (!thread) return JNI_ERR;
  jmethodID current = (*env)->GetStaticMethodID(env, thread, "currentApplication", "()Landroid/app/Application;");
  if (!current) return JNI_ERR;
  jobject app = (*env)->CallStaticObjectMethod(env, thread, current);
  if (!app) return JNI_ERR;
  const char *sig = "()Ljava/lang/ClassLoader;";
  jmethodID context_get = (*env)->GetMethodID(env, (*env)->GetObjectClass(env, app), "getClassLoader", sig);
  if (!context_get) return JNI_ERR;
  jobject expected = (*env)->CallObjectMethod(env, app, context_get);
  if (!expected) return fail(env, "no application loader");

  jclass main = (*env)->FindClass(env, "dev/apksim/gapsfixture/Main");
  if (!main) return JNI_ERR;
  jclass cls = (*env)->GetObjectClass(env, main);
  jmethodID get = (*env)->GetMethodID(env, cls, "getClassLoader", sig);
  if (!get) return JNI_ERR;
  // The getter takes no arguments. In particular the A variants can pass NULL.
  jobject loader = NULL;
  for (int i = 0; i < 6; i++) {
    switch (i) {
      case 0: loader = (*env)->CallObjectMethod(env, main, get); break;
      case 1: loader = loader_v(env, main, NULL, get); break;
      case 2: loader = (*env)->CallObjectMethodA(env, main, get, NULL); break;
      case 3: loader = (*env)->CallNonvirtualObjectMethod(env, main, cls, get); break;
      case 4: loader = loader_v(env, main, cls, get); break;
      default: loader = (*env)->CallNonvirtualObjectMethodA(env, main, cls, get, NULL); break;
    }
    if ((*env)->ExceptionCheck(env)) return JNI_ERR;
    if (!(*env)->IsSameObject(env, expected, loader)) return fail(env, "JNI and Context disagree on the app loader");
  }
  jobject boot = (*env)->CallObjectMethod(env, cls, get);
  if ((*env)->ExceptionCheck(env)) return JNI_ERR;
  if (boot) return fail(env, "bootstrap loader changed");

  jclass base = (*env)->FindClass(env, "java/lang/ClassLoader");
  if (!base) return JNI_ERR;
  jmethodID find = (*env)->GetMethodID(env, base, "findLibrary", "(Ljava/lang/String;)Ljava/lang/String;");
  if (!find) return JNI_ERR;
  jstring name = (*env)->NewStringUTF(env, "notintheapk");
  if (!name) return JNI_ERR;
  if (!(*env)->CallObjectMethod(env, loader, find, name)) return fail(env, "packaged library not found");
  return JNI_VERSION_1_6;
}
