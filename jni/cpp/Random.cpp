// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <jni.h>
#include <stdint.h>
#include <exception>
#include <fstream>
#include <limits>
#include <vector>

static JavaVM* cachedJVM = nullptr;

// Never hand out non-random bytes: terminate on any JNI failure or pending Java exception,
// like the /dev/urandom path and the other platform random sources.
static void checkOrTerminate(JNIEnv *env, bool ok) {
    if (env->ExceptionCheck()) {
        env->ExceptionDescribe(); // logs the Java cause (logcat / stderr) and clears it
        std::terminate();
    }
    if (!ok) {
        std::terminate();
    }
}

extern "C" {
    uint32_t random32();
    void random_buffer(uint8_t *buf, size_t len);
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *jvm, [[maybe_unused]] void *reserved) {
    cachedJVM = jvm;
    return JNI_VERSION_1_2;
}

uint32_t random32() {
    uint32_t result;
    random_buffer((uint8_t*) &result, sizeof(uint32_t));
    return result;
}

void random_buffer(uint8_t *buf, size_t len) {
    // Check whether the JVM instance has been set at `JNI_OnLoad`.
    // https://github.com/trustwallet/wallet-core/pull/3984
    if (cachedJVM == nullptr) {
        std::ifstream randomData("/dev/urandom", std::ios::in | std::ios::binary);
        if (!randomData.is_open()) {
            // Critical: cannot proceed without random source
            std::terminate();
        }

        randomData.read(reinterpret_cast<char*>(buf), static_cast<std::streamsize>(len));
        randomData.close();

        if (!randomData.good() || randomData.gcount() != static_cast<std::streamsize>(len)) {
            // Critical: failed to read required amount of random data
            std::terminate();
        }

        return;
    }

    if (len > static_cast<size_t>(std::numeric_limits<jsize>::max())) {
        // Critical: the request does not fit in a Java array
        std::terminate();
    }

    // Threads coming from Java are already attached and must stay attached. Only a native thread
    // gets attached here, and it is detached again before returning.
    JNIEnv *env = nullptr;
    bool attachedHere = false;
    jint state = cachedJVM->GetEnv((void **) &env, JNI_VERSION_1_2);
    if (state == JNI_EDETACHED) {
#if defined(__ANDROID__) || defined(ANDROID)
        state = cachedJVM->AttachCurrentThread(&env, nullptr);
#else
        state = cachedJVM->AttachCurrentThread((void **) &env, nullptr);
#endif
        attachedHere = true;
    }
    if (state != JNI_OK || env == nullptr) {
        // Critical: cannot reach the Java random source
        std::terminate();
    }

    // SecureRandom random = new SecureRandom();
    jclass secureRandomClass = env->FindClass("java/security/SecureRandom");
    checkOrTerminate(env, secureRandomClass != nullptr);
    jmethodID constructor = env->GetMethodID(secureRandomClass, "<init>", "()V");
    checkOrTerminate(env, constructor != nullptr);
    jobject random = env->NewObject(secureRandomClass, constructor);
    checkOrTerminate(env, random != nullptr);

    //byte array[] = new byte[len];
    const auto size = static_cast<jsize>(len);
    jbyteArray array = env->NewByteArray(size);
    checkOrTerminate(env, array != nullptr);

    //random.nextBytes(bytes);
    jmethodID nextBytes = env->GetMethodID(secureRandomClass, "nextBytes", "([B)V");
    checkOrTerminate(env, nextBytes != nullptr);
    env->CallVoidMethod(random, nextBytes, array);
    checkOrTerminate(env, true);

    env->GetByteArrayRegion(array, 0, size, reinterpret_cast<jbyte*>(buf));
    checkOrTerminate(env, true);

    // Wipe the random bytes from the Java heap instead of leaving them for the GC.
    const std::vector<jbyte> zeros(len, 0);
    env->SetByteArrayRegion(array, 0, size, zeros.data());
    checkOrTerminate(env, true);

    env->DeleteLocalRef(array);
    env->DeleteLocalRef(random);
    env->DeleteLocalRef(secureRandomClass);

    if (attachedHere) {
        cachedJVM->DetachCurrentThread();
    }
}
