#include "network/Discovery.h"
#include "platform/android/jni/JniHelper.h"

using cocos2d::JniHelper;

void lan::changeService(DiscoveryEnum mode, int generation, const std::string& name, int port) {
    JniHelper::callStaticVoidMethod("org.cocos2dx.cpp.RoomDiscovery", "change", generation, name,
                                    mode == DiscoveryEnum::STOP ? -1 : port);
}

extern "C" JNIEXPORT void JNICALL Java_org_cocos2dx_cpp_RoomDiscovery_changed(
    JNIEnv*, jclass, jint generation, jstring name, jstring address, jint port) {
    lan::serviceChanged(generation, JniHelper::jstring2string(name), JniHelper::jstring2string(address), port);
}

extern "C" JNIEXPORT void JNICALL Java_org_cocos2dx_cpp_RoomDiscovery_failed(
    JNIEnv*, jclass, jint generation) {
    lan::serviceFailed(generation);
}
