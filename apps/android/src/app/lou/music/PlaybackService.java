package app.lou.music;

import android.app.*;
import android.content.*;
import android.media.*;
import android.media.session.*;
import android.os.*;
import java.util.*;

public final class PlaybackService extends Service {
    public final class LocalBinder extends Binder { public PlaybackService service() { return PlaybackService.this; } }
    private final LocalBinder binder = new LocalBinder();
    public interface Listener { void changed(); }
    public Listener listener;
    private MediaPlayer media;
    private MediaSession session;
    private AudioManager audio;
    private List<Track> queue = new ArrayList<>();
    private int index = -1;
    public long activePlaylist = 0;
    private boolean playing = false, preparing = false, wantPlay = false;
    private static final String CHANNEL = "lou_playback";
    private final Handler discordHandler = new Handler(Looper.getMainLooper());
    private final Runnable discordTick = new Runnable() {
        public void run() { DiscordBridge.tick(); discordHandler.postDelayed(this,250); }
    };
    private final AudioManager.OnAudioFocusChangeListener focus = change -> {
        if (change <= 0 && change != AudioManager.AUDIOFOCUS_GAIN) pause();
    };
    @Override public void onCreate() {
        super.onCreate();
        audio = (AudioManager)getSystemService(AUDIO_SERVICE);
        if (Build.VERSION.SDK_INT >= 26)
            getSystemService(NotificationManager.class).createNotificationChannel(
                new NotificationChannel(CHANNEL,"Reproducción",NotificationManager.IMPORTANCE_LOW));
        session = new MediaSession(this,"Lou Music");
        session.setCallback(new MediaSession.Callback() {
            @Override public void onPlay() { resume(); }
            @Override public void onPause() { pause(); }
            @Override public void onSkipToNext() { next(); }
            @Override public void onSkipToPrevious() { previous(); }
            @Override public void onSeekTo(long pos) { if (media != null && !preparing) media.seekTo((int)pos); }
            @Override public void onStop() { pause(); }
        });
        session.setActive(true);
        if (DiscordBridge.available()) discordHandler.post(discordTick);
    }
    @Override public IBinder onBind(Intent intent) { return binder; }
    @Override public int onStartCommand(Intent intent, int flags, int startId) {
        if (intent != null && intent.getAction() != null) {
            switch (intent.getAction()) {
                case "toggle": if (playing || wantPlay) pause(); else resume(); break;
                case "next": next(); break;
                case "previous": previous(); break;
            }
        }
        return START_NOT_STICKY;
    }
    public Track current() { return index >= 0 && index < queue.size() ? queue.get(index) : null; }
    public List<Track> queueSnapshot() { return new ArrayList<>(queue); }
    public void jumpTo(int at) {
        if(at>=0 && at<queue.size()) { index=at; load(); }
    }
    public boolean playing() { return playing || (preparing && wantPlay); }
    public long position() { try { return media != null && !preparing ? media.getCurrentPosition() : 0; } catch (Exception e) { return 0; } }
    public void seek(long position) {
        if (media != null && !preparing) {
            try { media.seekTo((int)Math.max(0,Math.min(position,current().duration))); } catch (Exception ignored) {}
        }
    }
    public void play(List<Track> tracks, int at, boolean shuffle) {
        if (tracks.isEmpty() || at < 0 || at >= tracks.size()) return;
        activePlaylist = 0;
        queue = new ArrayList<>(tracks);
        Track first = queue.get(at);
        if (shuffle) {
            Collections.shuffle(queue);
            queue.remove(first); queue.add(0,first); index = 0;
        } else index = at;
        load();
    }
    public void togglePlaylist(long id, List<Track> tracks) {
        if (tracks.isEmpty()) return;
        if (activePlaylist == id && current() != null) { toggle(); return; }
        activePlaylist = id;
        queue = new ArrayList<>(tracks);
        Collections.shuffle(queue);
        index = 0;
        load();
    }
    private void release() {
        if (media != null) { media.release(); media = null; }
        playing = false; preparing = false;
    }
    private void load() {
        release();
        Track track = current(); if (track == null) return;
        wantPlay = true; preparing = true;
        startService(new Intent(this, PlaybackService.class));
        publish();
        try {
            MediaPlayer p = new MediaPlayer(); media = p;
            p.setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
            p.setWakeMode(this, PowerManager.PARTIAL_WAKE_LOCK);
            p.setDataSource(this, android.net.Uri.parse(track.uri));
            p.setOnPreparedListener(mp -> {
                if (mp != media) return;
                preparing = false;
                if (wantPlay && requestFocus()) { mp.start(); playing = true; }
                else { wantPlay = false; playing = false; }
                publish();
            });
            p.setOnCompletionListener(mp -> { if (mp == media) { if (index+1 < queue.size()) { index++; load(); } else pause(); } });
            p.setOnErrorListener((mp,what,extra) -> {
                if (mp == media) { release(); wantPlay = false; publish(); }
                return true;
            });
            p.prepareAsync();
        } catch (Exception e) { release(); wantPlay = false; publish(); }
    }
    private boolean requestFocus() {
        return audio.requestAudioFocus(focus,AudioManager.STREAM_MUSIC,AudioManager.AUDIOFOCUS_GAIN) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
    }
    public void toggle() { if (playing()) pause(); else resume(); }
    public void pause() {
        wantPlay = false;
        if (media != null && !preparing) { try { media.pause(); } catch (Exception ignored) {} }
        playing = false;
        audio.abandonAudioFocus(focus);
        publish();
    }
    public void resume() {
        if (current() == null) return;
        wantPlay = true;
        if (media == null) { load(); return; }
        if (!preparing && requestFocus()) { try { media.start(); playing = true; } catch (Exception ignored) { wantPlay = false; } }
        publish();
    }
    public void next() { if (index+1 < queue.size()) { index++; load(); } }
    public void previous() { if (index > 0) { index--; load(); } else if (media != null && !preparing) media.seekTo(0); }
    public void refreshDiscord() { DiscordBridge.update(this,current(),playing(),position()); }
    private PendingIntent action(String name, int code) {
        return PendingIntent.getService(this,code,new Intent(this,PlaybackService.class).setAction(name),
            PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
    }
    private void publish() {
        Track t = current();
        refreshDiscord();
        if (t != null) {
            session.setMetadata(new MediaMetadata.Builder().putString(MediaMetadata.METADATA_KEY_TITLE,t.title)
                .putString(MediaMetadata.METADATA_KEY_ARTIST,t.artist).putString(MediaMetadata.METADATA_KEY_ALBUM,t.album)
                .putLong(MediaMetadata.METADATA_KEY_DURATION,t.duration).build());
            long actions = PlaybackState.ACTION_PLAY | PlaybackState.ACTION_PAUSE | PlaybackState.ACTION_SKIP_TO_NEXT |
                PlaybackState.ACTION_SKIP_TO_PREVIOUS | PlaybackState.ACTION_SEEK_TO;
            session.setPlaybackState(new PlaybackState.Builder().setActions(actions)
                .setState(playing() ? PlaybackState.STATE_PLAYING : PlaybackState.STATE_PAUSED, position(), 1f).build());
            Notification.Builder n = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(this,CHANNEL) : new Notification.Builder(this);
            n.setSmallIcon(android.R.drawable.ic_media_play).setContentTitle(t.title).setContentText(t.artist)
                .setContentIntent(PendingIntent.getActivity(this,0,new Intent(this,MainActivity.class),
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE))
                .addAction(android.R.drawable.ic_media_previous,"Anterior",action("previous",1))
                .addAction(playing() ? android.R.drawable.ic_media_pause : android.R.drawable.ic_media_play,"Play / pausa",action("toggle",2))
                .addAction(android.R.drawable.ic_media_next,"Siguiente",action("next",3))
                .setStyle(new Notification.MediaStyle().setMediaSession(session.getSessionToken()).setShowActionsInCompactView(0,1,2))
                .setOngoing(playing());
            if (playing()) startForeground(11,n.build());
            else { stopForeground(false); getSystemService(NotificationManager.class).notify(11,n.build()); }
        }
        if (listener != null) listener.changed();
    }
    @Override public void onDestroy() {
        discordHandler.removeCallbacks(discordTick); DiscordBridge.close();
        listener = null; release(); audio.abandonAudioFocus(focus); session.release();
        getSystemService(NotificationManager.class).cancel(11); super.onDestroy();
    }
}
