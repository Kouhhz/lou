#include <jni.h>
#define DISCORDPP_IMPLEMENTATION
#include <discordpp.h>
#include <memory>
#include <string>
#include <ctime>

namespace {
std::shared_ptr<discordpp::Client> client;
uint64_t applicationId = 0;
std::string stringFromJava(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* text = env->GetStringUTFChars(value, nullptr);
    if (!text) return {};
    std::string result(text);
    env->ReleaseStringUTFChars(value, text);
    return result;
}
}
extern "C" JNIEXPORT void JNICALL
Java_app_lou_music_DiscordBridge_nativeUpdate(JNIEnv* env, jclass, jlong id, jstring title, jstring artist, jlong seconds) {
    if (!id) return;
    if (!client || applicationId != static_cast<uint64_t>(id)) {
        if (client) client->ClearRichPresence();
        client = std::make_shared<discordpp::Client>();
        applicationId = static_cast<uint64_t>(id);
        client->SetApplicationId(applicationId);
    }
    discordpp::Activity activity;
    activity.SetType(discordpp::ActivityTypes::Listening);
    activity.SetDetails(stringFromJava(env,title));
    activity.SetState(stringFromJava(env,artist));
    discordpp::ActivityTimestamps timestamps;
    timestamps.SetStart(std::time(nullptr) - seconds);
    activity.SetTimestamps(timestamps);
    client->UpdateRichPresence(activity, [](discordpp::ClientResult) {});
}
extern "C" JNIEXPORT void JNICALL
Java_app_lou_music_DiscordBridge_nativeClear(JNIEnv*, jclass) {
    if (client) client->ClearRichPresence();
}
extern "C" JNIEXPORT void JNICALL
Java_app_lou_music_DiscordBridge_nativeTick(JNIEnv*, jclass) { discordpp::RunCallbacks(); }
extern "C" JNIEXPORT void JNICALL
Java_app_lou_music_DiscordBridge_nativeClose(JNIEnv*, jclass) {
    if (client) client->ClearRichPresence();
    client.reset(); applicationId = 0;
}
