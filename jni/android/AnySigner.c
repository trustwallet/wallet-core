// SPDX-License-Identifier: Apache-2.0
//
// Copyright © 2017 Trust Wallet.

#include <jni.h>
#include <stdio.h>
#include <string.h>

#include "AnySigner.h"
#include "TWJNI.h"

jbyteArray JNICALL Java_wallet_core_java_AnySigner_nativeSign(JNIEnv *env, jclass thisClass, jbyteArray input, jint coin) {
    JNI_CHECK_NULL_AND_RETURN_NULL(env, input, "input");
    TWData *inputData = TWDataCreateWithJByteArray(env, input);
    TWData *outputData = TWAnySignerSign(inputData, coin);
    jbyteArray resultData = TWDataJByteArray(outputData, env);
    TWDataDelete(inputData);
    return resultData;
}

jboolean JNICALL Java_wallet_core_java_AnySigner_supportsJSON(JNIEnv *env, jclass thisClass, jint coin) {
    return TWAnySignerSupportsJSON(coin);
}

jstring JNICALL Java_wallet_core_java_AnySigner_signJSON(JNIEnv *env, jclass thisClass, jstring json, jbyteArray key, jint coin) {
    JNI_CHECK_NULL_AND_RETURN_NULL(env, json, "json");
    TWString *jsonString = TWStringCreateWithJString(env, json);
    JNI_CHECK_NULL_AND_RETURN_NULL(env, key, "key");
    TWData *keyData = TWDataCreateWithJByteArray(env, key);
    TWString *result = TWAnySignerSignJSON(jsonString, keyData, coin);
    TWDataDelete(keyData);
    TWStringDelete(jsonString);
    if (result == NULL) {
        return NULL;
    }
    return TWStringJString(result, env);
}

jbyteArray JNICALL Java_wallet_core_java_AnySigner_nativePlan(JNIEnv *env, jclass thisClass, jbyteArray input, jint coin) {
    JNI_CHECK_NULL_AND_RETURN_NULL(env, input, "input");
    TWData *inputData = TWDataCreateWithJByteArray(env, input);
    TWData *outputData = TWAnySignerPlan(inputData, coin);
    jbyteArray resultData = TWDataJByteArray(outputData, env);
    TWDataDelete(inputData);
    return resultData;
}

jbyteArray JNICALL Java_wallet_core_java_AnySigner_nativeSignWithPrivateKey(JNIEnv *env, jclass thisClass, jbyteArray input, jint coin, jobject key) {
    JNI_CHECK_NULL_AND_RETURN_NULL(env, input, "input");
    JNI_CHECK_NULL_AND_RETURN_NULL(env, key, "key");
    jclass keyClass = (*env)->GetObjectClass(env, key);
    jfieldID keyHandleFieldID = (*env)->GetFieldID(env, keyClass, "nativeHandle", "J");
    struct TWPrivateKey *keyInstance = (struct TWPrivateKey *) (*env)->GetLongField(env, key, keyHandleFieldID);
    (*env)->DeleteLocalRef(env, keyClass);

    TWData *inputData = TWDataCreateWithJByteArray(env, input);
    TWData *outputData = TWAnySignerSignWithPrivateKey(inputData, coin, keyInstance);
    TWDataDelete(inputData);
    if (outputData == NULL) {
        return NULL;
    }
    return TWDataJByteArray(outputData, env);
}
