// Adapt pre-attributionTag clients to the current SensorManager API.
#include <sensor/SensorManager.h>
#include <utils/String16.h>

namespace android {

// An explicit this pointer has the same ABI as the legacy member function.
// Keep the C++ return/argument types so the compiler handles the indirect
// sp<> result (r0 on ARM, x8 on AArch64) and String8/String16 lifetimes.
sp<SensorEventQueue> createEventQueueLegacy(
        SensorManager* sensorManager, String8 packageName, int mode)
        asm("_ZN7android13SensorManager16createEventQueueENS_7String8Ei");

sp<SensorEventQueue> createEventQueueLegacy(
        SensorManager* sensorManager, String8 packageName, int mode) {
    return sensorManager->createEventQueue(packageName, mode, String16(""));
}

}  // namespace android
