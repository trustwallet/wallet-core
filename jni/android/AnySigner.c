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

jobject JNICALL Java_wallet_core_java_AnySigner_nativeSignWithStoredKey(JNIEnv *env, jclass thisClass, jbyteArray input, jint coin, jobject key, jstring address, jbyteArray password) {
    JNI_CHECK_NULL_AND_RETURN_NULL(env, input, "input");
    JNI_CHECK_NULL_AND_RETURN_NULL(env, key, "key");
    JNI_CHECK_NULL_AND_RETURN_NULL(env, address, "address");
    JNI_CHECK_NULL_AND_RETURN_NULL(env, password, "password");
    jclass keyClass = (*env)->GetObjectClass(env, key);
    jfieldID keyHandleFieldID = (*env)->GetFieldID(env, keyClass, "nativeHandle", "J");
    struct TWStoredKey *keyInstance = (struct TWStoredKey *) (*env)->GetLongField(env, key, keyHandleFieldID);
    (*env)->DeleteLocalRef(env, keyClass);

    TWData *inputData = TWDataCreateWithJByteArray(env, input);
    TWString *addressString = TWStringCreateWithJString(env, address);
    TWData *passwordData = TWDataCreateWithJByteArray(env, password);
    struct TWStoredKeyResultData *result = TWAnySignerSignWithStoredKey(inputData, coin, keyInstance, addressString, passwordData);
    TWDataDelete(passwordData);
    TWStringDelete(addressString);
    TWDataDelete(inputData);

    jclass resultClass = (*env)->FindClass(env, "wallet/core/jni/StoredKeyResultData");
    jmethodID method = (*env)->GetStaticMethodID(env, resultClass, "createFromNative", "(J)Lwallet/core/jni/StoredKeyResultData;");
    return (*env)->CallStaticObjectMethod(env, resultClass, method, (jlong) result);
}
