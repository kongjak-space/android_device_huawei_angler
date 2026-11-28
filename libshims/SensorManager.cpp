// Forward the legacy 32-bit camera ABI, as in dragon commit
// 7d7a555f30b5ce5c884f84cb2e0f2c787cb97006. The first argument is the
// caller-owned sp<SensorEventQueue> return storage; String8/String16 are
// passed indirectly because they have non-trivial copy/destruction.
namespace android {

extern "C" void _ZN7android8String16C1EPKc(void** string, const char* value);
extern "C" void _ZN7android8String16D1Ev(void** string);

extern "C" void _ZN7android13SensorManager16createEventQueueENS_7String8EiNS_8String16E(
        void** result, void* sensorManager, void** packageName, int mode, void** attributionTag);

extern "C" void _ZN7android13SensorManager16createEventQueueENS_7String8Ei(
        void** result, void* sensorManager, void** packageName, int mode) {
    void* attributionTag;
    _ZN7android8String16C1EPKc(&attributionTag, "");
    _ZN7android13SensorManager16createEventQueueENS_7String8EiNS_8String16E(
            result, sensorManager, packageName, mode, &attributionTag);
    _ZN7android8String16D1Ev(&attributionTag);
}

}  // namespace android
