package app.lou.music;

import android.app.Activity;
import android.content.Context;

public final class DiscordBridge {
    private static boolean loaded, attached;
    static {
        try { System.loadLibrary("lou_discord"); loaded=true; }
        catch (UnsatisfiedLinkError ignored) {}
    }
    public static void attach(Activity activity) {
        if (!loaded) return;
        try {
            Class.forName("com.discord.socialsdk.DiscordSocialSdkInit")
                .getMethod("setEngineActivity",Activity.class).invoke(null,activity);
            attached=true;
        } catch (Exception e) { attached=false; }
    }
    public static boolean available() { return loaded && attached; }
    public static void update(Context context, Track track, boolean playing, long position) {
        if (!available()) return;
        android.content.SharedPreferences prefs=context.getSharedPreferences("discord",Context.MODE_PRIVATE);
        String id=prefs.getString("id","");
        if (!prefs.getBoolean("enabled",false) || id.isEmpty()) { nativeClear(); return; }
        try {
            long appId=Long.parseUnsignedLong(id);
            if (track==null || !playing) nativeClear();
            else nativeUpdate(appId,track.title,track.artist,position/1000);
        } catch (NumberFormatException ignored) {}
    }
    public static void tick() { if (available()) nativeTick(); }
    public static void close() { if (available()) nativeClose(); }
    private static native void nativeUpdate(long id,String title,String artist,long seconds);
    private static native void nativeClear();
    private static native void nativeTick();
    private static native void nativeClose();
}
