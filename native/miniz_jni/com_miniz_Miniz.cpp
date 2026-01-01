#include "com_miniz_Miniz.h"
#include "fileUtils.h"

JNIEXPORT jboolean JNICALL Java_com_miniz_Miniz_compressFile(JNIEnv* env, jclass clz, jstring jsrc, jstring jdst, jint jlevel)
{
	const char* src = env->GetStringUTFChars(jsrc, nullptr);
	const char* dst = env->GetStringUTFChars(jdst, nullptr);
	bool ok = compressFile(src, dst, (int)jlevel);
	env->ReleaseStringUTFChars(jsrc, src);
	env->ReleaseStringUTFChars(jdst, dst);
	return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_com_miniz_Miniz_decompressFile(JNIEnv* env, jclass clz, jstring jsrc, jstring jdst)
{
	const char* src = env->GetStringUTFChars(jsrc, nullptr);
	const char* dst = env->GetStringUTFChars(jdst, nullptr);
	bool ok = decompressFile(src, dst);
	env->ReleaseStringUTFChars(jsrc, src);
	env->ReleaseStringUTFChars(jdst, dst);
	return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_com_miniz_Miniz_compressDirectory(JNIEnv* env, jclass, jstring jsrc, jstring jdst, jint jlevel) {
	const char* src = env->GetStringUTFChars(jsrc, nullptr);
	const char* dst = env->GetStringUTFChars(jdst, nullptr);
	const bool ok = compressDirectory(src, dst, (int)jlevel);
	env->ReleaseStringUTFChars(jsrc, src);
	env->ReleaseStringUTFChars(jdst, dst);
	return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_com_miniz_Miniz_decompressDirectory(JNIEnv* env, jclass, jstring jsrc, jstring jdst) {
	const char* src = env->GetStringUTFChars(jsrc, nullptr);
	const char* dst = env->GetStringUTFChars(jdst, nullptr);
	const bool ok = decompressDirectory(src, dst);
	env->ReleaseStringUTFChars(jsrc, src);
	env->ReleaseStringUTFChars(jdst, dst);
	return ok ? JNI_TRUE : JNI_FALSE;
}



