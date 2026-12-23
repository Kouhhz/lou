package app.lou.music;

public final class Track {
    public final String uri, title, artist, album;
    public final long duration;
    public final boolean favorite;
    public Track(String uri, String title, String artist, String album, long duration, boolean favorite) {
        this.uri = uri; this.title = title; this.artist = artist; this.album = album;
        this.duration = duration; this.favorite = favorite;
    }
}
